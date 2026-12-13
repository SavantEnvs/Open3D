#!/usr/bin/env bash
#
# mayhem/build.sh — build Open3D with upstream's own CMake (headless) and the fuzz harnesses against it.
#
# Upstream's CMake fetches its third-party projects with ExternalProject at build time. mayhem/Dockerfile
# pre-fetches each one (upstream's pinned URL + SHA256) into /opt/toolchains/deps/open3d-3rdparty-0.20.0,
# laid out as OPEN3D_THIRD_PARTY_DOWNLOAD_DIR expects, plus a local git copy of tinyusdz (assimp's USD
# importer clones it). The rest comes from Debian through upstream's USE_SYSTEM_* switches. No network.
#
# Two static builds of libOpen3D (BUILD_SHARED_LIBS=ON fails to export with system TBB):
#   build-mayhem/fuzz : $SANITIZER_FLAGS + SanCov + -gdwarf-3; the harnesses in mayhem/harnesses link to it
#                       -> /mayhem/<fuzzer> and /mayhem/<fuzzer>-standalone
#   build-mayhem/test : normal flags -> build-mayhem/o3d_selftest, which mayhem/test.sh runs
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
O3D_DEPS=/opt/toolchains/deps/open3d-3rdparty-0.20.0
# assimp 6.0.5's USD importer FetchContent-clones tinyusdz; this gitconfig redirects it to the staged copy.
export GIT_CONFIG_GLOBAL=/opt/toolchains/deps/tinyusdz-6050eef9/gitconfig

# build_open3d <dir> <flags>: configure, build and install libOpen3D into <dir>/install
build_open3d() {
    local dir="$1" flags="$2"
    mkdir -p "$dir"
    # ExternalProject extracts some sources (vkmemalloc_hpp) into the download dir, so it must be
    # writable: a symlink copy of the read-only staged dir.
    rm -rf "$dir/3rdparty_downloads"
    cp -rs "$O3D_DEPS" "$dir/3rdparty_downloads"
    cmake -S . -B "$dir/build" \
        -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_C_FLAGS="$flags" -DCMAKE_CXX_FLAGS="$flags" \
        -DCMAKE_C_FLAGS_RELEASE="" -DCMAKE_CXX_FLAGS_RELEASE="" \
        -DCMAKE_INSTALL_PREFIX="$dir/install" \
        -DOPEN3D_THIRD_PARTY_DOWNLOAD_DIR="$dir/3rdparty_downloads" \
        -DBUILD_SHARED_LIBS=OFF -DBUILD_GUI=OFF -DBUILD_PYTHON_MODULE=OFF -DBUILD_EXAMPLES=OFF \
        -DBUILD_UNIT_TESTS=OFF -DBUILD_BENCHMARKS=OFF -DBUILD_WEBRTC=OFF -DBUILD_ISPC_MODULE=OFF \
        -DBUILD_CUDA_MODULE=OFF -DBUILD_SYCL_MODULE=OFF -DBUILD_LIBREALSENSE=OFF -DBUILD_AZURE_KINECT=OFF \
        -DWITH_IPP=OFF -DUSE_BLAS=ON -DUSE_SYSTEM_BLAS=ON -DWITH_MINIZIP=ON -DDEVELOPER_BUILD=OFF \
        -DUSE_SYSTEM_EIGEN3=ON -DUSE_SYSTEM_FMT=ON -DUSE_SYSTEM_JSONCPP=ON -DUSE_SYSTEM_NANOFLANN=ON \
        -DUSE_SYSTEM_QHULLCPP=ON -DUSE_SYSTEM_PNG=ON -DUSE_SYSTEM_JPEG=ON -DUSE_SYSTEM_TBB=ON \
        -DUSE_SYSTEM_CURL=ON -DUSE_SYSTEM_OPENSSL=ON -DUSE_SYSTEM_ZEROMQ=ON -DUSE_SYSTEM_MSGPACK=ON \
        -DUSE_SYSTEM_GLEW=ON -DUSE_SYSTEM_GLFW=ON
    cmake --build "$dir/build" -j"$MAYHEM_JOBS"
    cmake --install "$dir/build" > /dev/null
}

# safe_stack_ldflags <dir>: upstream's hardening flags compile a static libOpen3D with -fsanitize=safe-stack
# when the compiler accepts it (not alongside ASan), and every executable linking it must then link with it.
safe_stack_ldflags() {
    if grep -qa __safestack_unsafe_stack_ptr "$1/install/lib/libOpen3D.a"; then
        echo "-fsanitize=safe-stack"
    fi
}

# 1) Open3D sanitized + DWARF 3 + SanCov. -fsanitize=fuzzer-no-link (unconditional, also with
# SANITIZER_FLAGS empty) instruments the library for coverage; $LIB_FUZZING_ENGINE links the runtime.
FUZZ_FLAGS="-O1 $SANITIZER_FLAGS -fsanitize=fuzzer-no-link $DEBUG_FLAGS"
build_open3d "$OUT/fuzz" "$FUZZ_FLAGS"
cmake -S mayhem/harnesses -B "$OUT/fuzz/harnesses" -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_C_FLAGS="$SANITIZER_FLAGS $DEBUG_FLAGS" -DCMAKE_CXX_FLAGS="$FUZZ_FLAGS" \
    -DCMAKE_C_FLAGS_RELEASE="" -DCMAKE_CXX_FLAGS_RELEASE="" \
    -DCMAKE_EXE_LINKER_FLAGS="$(safe_stack_ldflags "$OUT/fuzz")" \
    -DCMAKE_PREFIX_PATH="$OUT/fuzz/install" -DO3D_MODE=fuzz -DO3D_OUT="$SRC" \
    -DFUZZ_ENGINE="$LIB_FUZZING_ENGINE" -DSTANDALONE_MAIN="$STANDALONE_FUZZ_MAIN" \
    -DLSAN_OFF="$SRC/mayhem/lsan_off.cc"   # LSan off at build time, linked into every fuzz + standalone binary
cmake --build "$OUT/fuzz/harnesses" -j"$MAYHEM_JOBS"

# 2) the functional oracle, with normal (unsanitized) flags
build_open3d "$OUT/test" "-O2 $COVERAGE_FLAGS"
cmake -S mayhem/harnesses -B "$OUT/test/selftest" -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_CXX_FLAGS="-O2 $COVERAGE_FLAGS" -DCMAKE_CXX_FLAGS_RELEASE="" \
    -DCMAKE_EXE_LINKER_FLAGS="$(safe_stack_ldflags "$OUT/test")" \
    -DCMAKE_PREFIX_PATH="$OUT/test/install" -DO3D_MODE=test -DO3D_OUT="$OUT"
cmake --build "$OUT/test/selftest" -j"$MAYHEM_JOBS"
echo "build.sh: done"
