# syntax=docker/dockerfile:1.7
#
# Commit-image Dockerfile (SMALL form, PREFERRED) — builds ON TOP of the org C/C++ base
# image (ghcr.io/savantenvs/base). The base already provides debian + clang/llvm +
# libFuzzer/afl++ + the identities + the build-contract ENV, so this only adds the
# per-commit build (built on top of the prebuilt base, rather than building the toolchain in-image).
#
# Build (from the repo root):
#   DOCKER_BUILDKIT=1 docker build -f mayhem/Dockerfile \
#       --build-arg COMMIT=$(git rev-parse HEAD) \
#       [--build-arg SOURCE_DATE_EPOCH=$(date +%s)] \
#       -t mytag .

# The org base, pinned to a fixed DATE-tagged base (YYYYMMDD; shared by all integrations
# minted against it). Use the current dated tag; pin by digest in production: ...base@sha256:<digest>.
FROM ghcr.io/savantenvs/base:20261023

ARG COMMIT
ARG REPO_URL
# SOURCE_DATE_EPOCH stays an ARG (available to build.sh); do NOT bake it as an ENV — an
# empty value breaks clang ("must be a non-negative decimal integer") both here and for
# any in-image rebuild. build.sh unsets it when empty.
ARG SOURCE_DATE_EPOCH

# Sanitizer override: the base exports SANITIZER_FLAGS (ASan+UBSan, halting) as the default.
# To change it for a build (e.g. ASan-only, or add MSan): --build-arg SANITIZER_FLAGS="...".
# Declare it WITHOUT a default (no '='): an undefaulted ARG lets the base ENV flow through to
# build.sh when not passed, and an explicit --build-arg overrides it. (An empty default — `=` —
# would instead shadow the base ENV and silently wipe the sanitizers.)
ARG SANITIZER_FLAGS
# Coverage (optional, off by default): instrument the TEST build to measure how much of the project
# the suite exercises — --build-arg COVERAGE_FLAGS="-fprofile-instr-generate -fcoverage-mapping".
# Empty by default (no effect on the normal oracle build); build.sh appends it to the test build only.
ARG COVERAGE_FLAGS=
# Build parallelism (optional). build.sh falls back to nproc when unset: --build-arg MAYHEM_JOBS=8
ARG MAYHEM_JOBS=

# Build dependencies. The current build (mayhem/build.sh) compiles the legacy-I/O source subset and needs
# Eigen, fmt, jsoncpp, TBB, Qhull, nanoflann, libpng, libjpeg and the VTK/GLEW/GLFW headers. The rest of
# this list is what upstream's real CMake build (headless: BUILD_GUI=OFF, no WebRTC/ML/Python/ISPC/IPP,
# USE_BLAS=ON) resolves from the system with its USE_SYSTEM_* switches: OpenBLAS/LAPACKE, curl, OpenSSL,
# ZeroMQ/cppzmq, msgpack, minizip (WITH_MINIZIP=ON), X11/GL/EGL. Debian's assimp 5.4 lacks texture types
# FileASSIMP.cpp uses, so assimp is upstream's pinned 6.0.5, staged below with the other downloads.
# (re-pin to SOURCE_DATE_EPOCH first for reproducibility — repro-sources-list.sh ships in the base):
USER root
RUN ([ -n "$SOURCE_DATE_EPOCH" ] && repro-sources-list.sh || true) ; \
    apt-get update && apt-get install -yq --no-install-recommends \
      libeigen3-dev libfmt-dev libjsoncpp-dev libtbb-dev libqhull-dev libnanoflann-dev \
      libglew-dev libglfw3-dev libvtk9-dev libpng-dev libjpeg-dev zlib1g-dev \
      libopenblas-dev liblapacke-dev libcurl4-openssl-dev libssl-dev libzmq3-dev cppzmq-dev \
      libmsgpack-cxx-dev libminizip-dev libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev \
      libxi-dev libgl-dev libegl-dev \
 && rm -rf /var/lib/apt/lists/*

# Upstream's ExternalProject downloads for that headless configuration, pre-fetched with the exact URL and
# SHA256 pinned in 3rdparty/<name>/<name>.cmake, laid out as upstream's OPEN3D_THIRD_PARTY_DOWNLOAD_DIR
# (<subdir>/<file>). ExternalProject skips a download whose file is present with a matching hash, so a
# CMake build pointed here (-DOPEN3D_THIRD_PARTY_DOWNLOAD_DIR=<writable symlink copy of this dir>) runs
# offline. vtk is upstream's own prebuilt static VTK 9.1 (BUILD_VTK_FROM_SOURCE=OFF is upstream's Linux
# default); everything else is source.
ARG O3D_DEPS=/opt/toolchains/deps/open3d-3rdparty-0.20.0
RUN set -e; mkdir -p "$O3D_DEPS"; cd "$O3D_DEPS"; \
    while read -r sub file sha url; do \
      mkdir -p "$sub"; curl -fsSL --retry 3 -o "$sub/$file" "$url"; \
      echo "$sha  $sub/$file" | sha256sum -c -; \
    done <<'DEPS'
assimp v6.0.5.zip 89e477e89df739ecc7dd21874897ac2e70c8944eb1074fbdbbdbf4dd2de6a403 https://github.com/assimp/assimp/archive/refs/tags/v6.0.5.zip
embree v4.4.0.tar.gz acb517b0ea0f4b442235d5331b69f96192c28da6aca5d5dde0cbe40799638d5c https://github.com/embree/embree/archive/refs/tags/v4.4.0.tar.gz
poisson 24c9c88c1404edc43c29b9e770fc4cb8155c15b2.tar.gz a8409aa218bedc239d0768299fa7e63287e00b1cc632457a051bc3a91e372cab https://github.com/isl-org/Open3D-PoissonRecon/archive/24c9c88c1404edc43c29b9e770fc4cb8155c15b2.tar.gz
spz archive.tar 266c144fddb87f428495bbe1e44748fc3f1e5bfaa9e354a5d0d0284c4f8946cc https://codeload.github.com/nianticlabs/spz/tar.gz/refs/tags/v3.0.0
tinygltf 72f4a55edd54742bca1a71ade8ac70afca1d3f07.tar.gz 9e848dcf0ec7dcb352ced782aea32064a63a51b3c68ed14c68531e08632a2d90 https://github.com/syoyo/tinygltf/archive/72f4a55edd54742bca1a71ade8ac70afca1d3f07.tar.gz
tinyobjloader v2.0.0rc8.tar.gz b8c972dfbbcef33d55554e7c9031abe7040795b67778ad3660a50afa7df6ec56 https://github.com/tinyobjloader/tinyobjloader/archive/refs/tags/v2.0.0rc8.tar.gz
uvatlas DirectX-Headers-v1.606.3.tar.gz bf0183981e505336e918609374907c934b99eb61c0826d75a5649f41568abc4b https://github.com/microsoft/DirectX-Headers/archive/v1.606.3/DirectX-Headers-v1.606.3.tar.gz
uvatlas DirectXMath-may2022.tar.gz b2c5b419ca2c567860f7c204c9c0890573e8a58c8d877473e4f3ba6b851ca4ce https://github.com/microsoft/DirectXMath/archive/may2022/DirectXMath-may2022.tar.gz
uvatlas may2022.tar.gz 591516913a0f3c381f1fd01647cb1b8d1eeade575d1c726ae8f5dd9f83b81754 https://github.com/microsoft/UVAtlas/archive/refs/tags/may2022.tar.gz
vkmemalloc vk_mem_alloc.h 90ce12fc4a2466235a09ae02905dd0c13aee80c1bbf11b331ab61230c2ceb112 https://github.com/GPUOpen-LibrariesAndSDKs/VulkanMemoryAllocator/raw/refs/tags/v3.3.0/include/vk_mem_alloc.h
vkmemalloc_hpp VulkanMemoryAllocator-Hpp-3.3.0.tar.gz 8c2a0573babe1f86f3241d12b4c9df40bb944649b7f4239c1c611797f8af6cd5 https://github.com/YaaZ/VulkanMemoryAllocator-Hpp/releases/download/v3.3.0%2B3/VulkanMemoryAllocator-Hpp-3.3.0.tar.gz
vtk vtk_9.1_linux_x86_64.tar.gz 28e36654ed18aa9f668a0486a6c3d26a0ca6cf6a593dbd15be4736b40880a82b https://github.com/isl-org/open3d_downloads/releases/download/vtk/vtk_9.1_linux_x86_64.tar.gz
vulkan_headers v1.4.349.tar.gz d7b84712f8469657baa37a436d1a23efbf0a6354fc8835b6758ef036e15dcc14 https://github.com/KhronosGroup/Vulkan-Headers/archive/refs/tags/v1.4.349.tar.gz
zstd zstd-1.5.7.tar.gz eb33e51f49a15e023950cd7825ca74a4a2b43db8354825ac24fc1b7ee09e6fa3 https://github.com/facebook/zstd/releases/download/v1.5.7/zstd-1.5.7.tar.gz
DEPS
# assimp 6.0.5's USD importer FetchContent-clones tinyusdz at a pinned commit. Stage that commit as a local
# git repo plus a gitconfig that redirects the URL to it (url.insteadOf) and marks the root-owned repo safe;
# the build exports GIT_CONFIG_GLOBAL=/opt/toolchains/deps/tinyusdz-6050eef9/gitconfig. (Env-scoped
# GIT_CONFIG_COUNT does not reach the local upload-pack, so the safe.directory check fails with it.)
ARG TINYUSDZ_COMMIT=6050eef932f7d2788656d63297aa488fb0961ed1
RUN d=/opt/toolchains/deps/tinyusdz-6050eef9 && mkdir -p "$d" && git init -q --bare "$d/src.git" \
 && git -C "$d/src.git" fetch -q --depth 1 https://github.com/lighttransport/tinyusdz "$TINYUSDZ_COMMIT" \
 && git -C "$d/src.git" update-ref refs/heads/master "$TINYUSDZ_COMMIT" \
 && git -C "$d/src.git" symbolic-ref HEAD refs/heads/master \
 && test "$(git -C "$d/src.git" rev-parse HEAD)" = "$TINYUSDZ_COMMIT" \
 && printf '[safe]\n\tdirectory = %s\n[url "%s"]\n\tinsteadOf = https://github.com/lighttransport/tinyusdz\n' \
      "$d/src.git" "$d/src.git" > "$d/gitconfig"
RUN chmod -R a+rX /opt/toolchains/deps
USER mayhem

# Anything the upstream build would download, or a library apt lacks or ships at the wrong version, is
# built once from pinned source into a static prefix under /opt/toolchains/deps/<name>-<version>/
# (root-owned, world-readable, no .so); build.sh just points at it, e.g. via PKG_CONFIG_PATH
# (SPEC §6.2 item 19). The source stays in $d/src and the build runs out of tree with -gdwarf-3, so
# backtraces show /opt/toolchains/deps/... paths and the harness binary stays DWARF <= 3. Example:
#   USER root
#   ARG JANSSON_VER=2.14.1
#   ARG JANSSON_SHA256=<sha256 of the tarball>
#   RUN d=/opt/toolchains/deps/jansson-${JANSSON_VER} && mkdir -p "$d/src" /tmp/dep-build \
#    && curl -fsSL -o /tmp/dep.tgz \
#         https://github.com/akheron/jansson/releases/download/v${JANSSON_VER}/jansson-${JANSSON_VER}.tar.gz \
#    && echo "${JANSSON_SHA256}  /tmp/dep.tgz" | sha256sum -c - \
#    && tar -xzf /tmp/dep.tgz --strip-components=1 -C "$d/src" && cd /tmp/dep-build \
#    && "$d/src/configure" --prefix="$d" --disable-shared --enable-static CFLAGS="-O2 -g -gdwarf-3" \
#    && make -j"$(nproc)" install \
#    && cd / && rm -rf /tmp/dep-build /tmp/dep.tgz && chmod -R a+rX "$d"
#   USER mayhem

# Source enters from the build CONTEXT (the CI checkout): the FULL repo (incl. .git
# history) is copied to /mayhem as `mayhem`; build.sh builds in place.
USER mayhem
WORKDIR /mayhem
COPY --chown=2000:2000 . /mayhem

# Anything a Dockerfile step materializes into the tree (downloaded fixtures, generated headers,
# vendored deps) MUST be committed or (re)created by build.sh: rlenv's patch grader runs
# `git clean -ffdX` before every graded build, so a gitignored, untracked file is gone by then and
# every honest patch scores zero (SPEC §6.2 item 16; verify-repo.sh checks it).
#
# OPTIONAL compile-cache pre-fill (SPEC §6.2 item 18). Bases minted with /opt/mayhem/ccache/prefill
# run the build under rlenv's pinned ccache, so the patch grader's first (otherwise cold) rebuild is
# warm — this is what keeps large C/C++ targets inside the build time limit. Older bases fall back to
# the plain build; a missing or stale pre-fill only costs a cold cache. Never enable ccache in
# build.sh or via ENV/PATH, and keep the compiler resolving by name (CC=clang) or nothing is cached.
RUN if [ -x /opt/mayhem/ccache/prefill ]; then /opt/mayhem/ccache/prefill bash mayhem/build.sh; \
    else bash mayhem/build.sh; fi

# Run the project's functional tests at build time IF the repo ships them (mayhem/test.sh is
# optional — omit it only when the repo has no tests meaningful for RL). A failing suite fails the
# image build, so the commit image is guaranteed to build AND pass its own tests.
RUN if [ -f mayhem/test.sh ]; then bash mayhem/test.sh; else echo "no mayhem/test.sh — repo ships no functional tests"; fi

LABEL org.opencontainers.image.source="${REPO_URL}" \
      org.opencontainers.image.revision="${COMMIT}" \
      rlenv.tier="commit" \
      rlenv.source_date_epoch="${SOURCE_DATE_EPOCH}" \
      rlenv.user="mayhem"

USER mayhem
WORKDIR /mayhem
