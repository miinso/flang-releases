# the compiler gets its musl, mimalloc and clang from here. a fixed release takes only the
# updates of its own line
FROM alpine:3.25

# the preset links mimalloc into the compiler, in place of the allocator of musl, which goes
# to the kernel for memory all the time. it takes libmimalloc-insecure.a, the one with the
# defaults of upstream: alpine's libmimalloc.a has extra checks. the preset also asks for
# - 8 MB thread stacks, as with glibc. musl has 128 KB, too few for the passes of flang
# - no _FORTIFY_SOURCE, no stack protector. alpine's clang turns them on by itself
RUN apk add --no-cache \
    build-base \
    clang \
    # clang-dev \
    cmake \
    # ninja \
    python3 \
    git \
    mold \
    mimalloc2-dev \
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

# flang computes constants with the C library it is linked with. musl computes some long
# double functions in double: the real ones where long double has 113 bits (arm64), the
# complex ones everywhere. constants.c has them with all their digits. they go into an
# archive that comes ahead of musl's. the tests run on the architecture of the image
COPY docker/llvm-musl-builder/constants /tmp/constants
RUN apk add --no-cache --virtual .tests gtest-dev && \
    cd /tmp/constants && \
    clang -O2 -c constants.c && \
    ar rcs /usr/local/lib/libconstants.a constants.o && \
    clang++ -fno-builtin constants_test.cc /usr/local/lib/libconstants.a -lgtest_main -lgtest -o constants_test && \
    clang++ wide_test.cc -lgtest_main -lgtest -o wide_test && \
    ./wide_test && ./constants_test && \
    apk del .tests && \
    rm -rf /tmp/constants

WORKDIR /work

# env vars
ENV CC=clang
ENV CXX=clang++
# ENV FC=gfortran
# ENV SCCACHE_DIR=/cache/sccache
ENV SCCACHE_CACHE_SIZE="10G"

CMD ["/bin/bash"]
