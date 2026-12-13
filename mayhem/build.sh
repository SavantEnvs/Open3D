#!/usr/bin/env bash
#
# mayhem/build.sh — build Open3D's headless legacy I/O + geometry core and its fuzz harnesses.
#
# Upstream's CMake build downloads ~25 ExternalProject tarballs (VTK, assimp, embree, TBB,
# OpenBLAS, filament, ...) and links one monolithic libOpen3D, including the tensor core, GUI
# and ML layers. The fuzzed code here (file readers in cpp/open3d/io, geometry algorithms in
# cpp/open3d/geometry) only needs Eigen, fmt, jsoncpp, TBB, Qhull, nanoflann and the in-tree
# rply/liblzf, so this compiles exactly those upstream sources (mayhem/srcs.txt) against the
# Debian -dev packages installed by mayhem/Dockerfile: no network, nothing downloaded.
#
# Outputs: /mayhem/<fuzzer> and /mayhem/<fuzzer>-standalone per harness, and
# /mayhem/build-mayhem/o3d_selftest (normal flags) that mayhem/test.sh runs.
set -euo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH

: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
: "${SRC:=/mayhem}"
export SANITIZER_FLAGS DEBUG_FLAGS CC CXX LIB_FUZZING_ENGINE MAYHEM_JOBS COVERAGE_FLAGS

cd "$SRC"
OUT="$SRC/build-mayhem"   # matches upstream's .gitignore `build*/`
INC=(-Icpp -I3rdparty -I3rdparty/tomasakeninemoeller/include -I3rdparty/liblzf -I3rdparty/liblzf/liblzf
     -I3rdparty/rply/rply -I/usr/include/eigen3 -I/usr/include/jsoncpp -I/usr/include/vtk-9.3)
DEFS=(-DOPEN3D_STATIC)
LIBS=(-lpng -ljpeg -lz -ljsoncpp -lfmt -ltbb -lqhullcpp -lqhull_r -lpthread -lm)

# Symbols this partial build deliberately leaves out. BoundingVolume.cpp's minimal-OBB/OBE paths
# call into the tensor core (open3d::core / open3d::t, needs the full CMake build + VTK), and
# TriangleMeshIO.cpp's format table names the assimp/tinygltf/tinyobjloader readers. None of them
# is reachable from the harnesses or the self-test; the link reports them as warnings and this
# allowlist fails the build if anything ELSE is unresolved. -no-pie: in a PIE the loader rejects
# the unresolved PLT slots at startup; non-PIE resolves them statically to 0.
ALLOWED_UNRESOLVED='open3d::core::|open3d::t::|for open3d::core::|for open3d::t::|open3d::io::(Read|Write)TriangleMesh(From|To)(OBJ|GLTF|ASSIMP)|open3d::io::ReadTriangleMeshUsingASSIMP|vtksys::|vtk[A-Za-z]+::'

# link <out> <objects/flags...>: link, then check every unresolved symbol against the allowlist
link() {
    local out="$1"; shift
    local log
    log=$($CXX "$@" -no-pie -Wl,--warn-unresolved-symbols -o "$out" 2>&1) || { echo "$log" >&2; return 1; }
    local bad
    bad=$(echo "$log" | grep -o "undefined reference to \`[^']*'" | sort -u | grep -Ev "$ALLOWED_UNRESOLVED" || true)
    if [ -n "$bad" ]; then echo "unexpected unresolved symbols in $out:" >&2; echo "$bad" >&2; rm -f "$out"; return 1; fi
}

# compile_lib <objdir> <flags...>: every source in mayhem/srcs.txt -> <objdir>/libopen3d_fuzz.a
compile_lib() {
    local dir="$1"; shift
    mkdir -p "$dir"
    export O3D_FLAGS="$*" O3D_DIR="$dir" O3D_INC="${INC[*]} ${DEFS[*]}"
    grep -v '^#' mayhem/srcs.txt | grep . | xargs -P"$MAYHEM_JOBS" -I{} bash -c '
        f="$1"; o="$O3D_DIR/$(echo "$f" | tr / _).o"
        case "$f" in
          *.c) $CC $O3D_FLAGS $O3D_INC -w -c "$f" -o "$o" ;;
          *)   $CXX -std=c++17 $O3D_FLAGS $O3D_INC -w -c "$f" -o "$o" ;;
        esac' _ {}
    rm -f "$dir/libopen3d_fuzz.a"
    ar rcs "$dir/libopen3d_fuzz.a" "$dir"/*.o
}

# 1) the project, sanitized + DWARF 3 + SanCov, and the harnesses linked against it.
# -fsanitize=fuzzer-no-link (unconditional, also with SANITIZER_FLAGS empty) instruments the library
# and harness objects for coverage; $LIB_FUZZING_ENGINE at link time only adds the libFuzzer runtime.
COV=-fsanitize=fuzzer-no-link
compile_lib "$OUT/fuzz" -O1 $SANITIZER_FLAGS $COV $DEBUG_FLAGS
$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c "$STANDALONE_FUZZ_MAIN" -o "$OUT/standalone_main.o"
$CXX $SANITIZER_FLAGS $DEBUG_FLAGS -c mayhem/lsan_off.cc -o "$OUT/lsan_off.o"
for h in mayhem/harnesses/fuzz_*.cpp; do
    name=$(basename "$h" .cpp)
    $CXX -std=c++17 -O1 $SANITIZER_FLAGS $COV $DEBUG_FLAGS "${INC[@]}" "${DEFS[@]}" -Imayhem/harnesses \
        -c "$h" -o "$OUT/$name.o"
    link "$SRC/$name" $SANITIZER_FLAGS $DEBUG_FLAGS $LIB_FUZZING_ENGINE "$OUT/$name.o" "$OUT/lsan_off.o" \
        "$OUT/fuzz/libopen3d_fuzz.a" "${LIBS[@]}"
    link "$SRC/$name-standalone" $SANITIZER_FLAGS $COV $DEBUG_FLAGS "$OUT/standalone_main.o" "$OUT/$name.o" \
        "$OUT/lsan_off.o" "$OUT/fuzz/libopen3d_fuzz.a" "${LIBS[@]}"
done

# 2) the functional oracle, with normal (unsanitized) flags
compile_lib "$OUT/test" -O2 $COVERAGE_FLAGS
$CXX -std=c++17 -O2 $COVERAGE_FLAGS "${INC[@]}" "${DEFS[@]}" -c mayhem/test/o3d_selftest.cpp -o "$OUT/o3d_selftest.o"
link "$OUT/o3d_selftest" $COVERAGE_FLAGS "$OUT/o3d_selftest.o" "$OUT/test/libopen3d_fuzz.a" "${LIBS[@]}"
echo "build.sh: done"
