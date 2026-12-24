FROM alpine:latest

RUN apk add --no-cache \
    build-base \
    clang \
    # clang-dev \
    cmake \
    # ninja \
    python3 \
    git \
    mold \
    # llvm \
    # llvm-dev \
    # llvm-static \
    # gfortran \
    bash \
    curl \
    tar \
    xz \
    unzip \
    linux-headers

# alpine default is 1.9, we need post 1.9
# ARG NINJA_VERSION=1.13.2
# RUN cd /tmp && \
#     wget -q https://github.com/ninja-build/ninja/archive/refs/tags/v${NINJA_VERSION}.tar.gz && \
#     tar xzf v${NINJA_VERSION}.tar.gz && \
#     cd ninja-${NINJA_VERSION} && \
#     cmake -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF && \
#     cmake --build build && \
#     cp build/ninja /usr/local/bin/ && \
#     cd / && \
#     rm -rf /tmp/ninja-${NINJA_VERSION} /tmp/v${NINJA_VERSION}.tar.gz && \
#     ninja --version

# sccache
ARG SCCACHE_VERSION=v0.20.1
RUN ARCH=$(uname -m) && \
    if [ "$ARCH" = "x86_64" ]; then SCCACHE_ARCH="x86_64"; \
    elif [ "$ARCH" = "aarch64" ]; then SCCACHE_ARCH="aarch64"; \
    else echo "Unsupported architecture: $ARCH" && exit 1; fi && \
    curl -L "https://github.com/mozilla/sccache/releases/download/${SCCACHE_VERSION}/sccache-${SCCACHE_VERSION}-${ARCH}-unknown-linux-musl.tar.gz" \
    -o sccache.tar.gz && \
    tar xzf sccache.tar.gz && \
    mv sccache-${SCCACHE_VERSION}-${ARCH}-unknown-linux-musl/sccache /usr/local/bin/ && \
    chmod +x /usr/local/bin/sccache && \
    rm -rf sccache.tar.gz sccache-${SCCACHE_VERSION}-${ARCH}-unknown-linux-musl

# flang computes constants with the C library it is linked with. musl computes these
# long double functions in double: the real ones where long double has 113 bits
# (arm64), the complex ones everywhere. openlibm has them. they go into an archive
# that comes ahead of musl's, and all else of openlibm stays hidden. the complex ones
# of musl that are not here call these. asin and acos come from a file of our own
ARG OPENLIBM_COMMIT=5fe399749f9276eaa0b8403e507470da05cbbb3f
ARG OPENLIBM_FUNCTIONS="acoshl asinhl coshl erfl erfcl expl expm1l lgammal lgammal_r log10l log1pl log2l logl powl \
    sinhl tanhl tgammal catanl ccoshl cexpl clogl cpowl csinhl csqrtl ctanhl"
COPY docker/llvm-musl-builder/openlibm.patch docker/llvm-musl-builder/casin.c /tmp/
RUN git clone -q --depth 1 -b v0.8.8 https://github.com/JuliaMath/openlibm /tmp/openlibm && \
    cd /tmp/openlibm && \
    [ "$(git rev-parse HEAD)" = "${OPENLIBM_COMMIT}" ] && \
    git apply /tmp/openlibm.patch && \
    make -s -j"$(nproc)" CC=clang libopenlibm.a && \
    ld -r --whole-archive libopenlibm.a -o all.o && \
    printf '%s\n' ${OPENLIBM_FUNCTIONS} > keep && \
    objcopy --keep-global-symbols=keep all.o longdouble.o && \
    [ "$(nm --defined-only longdouble.o | grep -c ' [TW] ')" = "$(wc -l < keep)" ] && \
    clang -O2 -c /tmp/casin.c -o casin.o && \
    ar rcs /usr/local/lib/libconstants.a longdouble.o casin.o && \
    rm -rf /tmp/openlibm /tmp/openlibm.patch /tmp/casin.c

WORKDIR /work

# env vars
ENV CC=clang
ENV CXX=clang++
# ENV FC=gfortran
# ENV SCCACHE_DIR=/cache/sccache
ENV SCCACHE_CACHE_SIZE="10G"

CMD ["/bin/bash"]
