# the compiler runs on each distribution with glibc 2.28 or later: this image has 2.28
FROM quay.io/almalinuxorg/8-base:8

RUN dnf -y install \
      clang \
      cmake \
      git \
      lld \
      python3.12 \
      tar \
      wget \
      which \
      xz && \
    dnf clean all

ARG SCCACHE_VERSION=v0.20.1
RUN ARCH=$(uname -m) && \
    curl -fsSL "https://github.com/mozilla/sccache/releases/download/${SCCACHE_VERSION}/sccache-${SCCACHE_VERSION}-${ARCH}-unknown-linux-musl.tar.gz" | \
      tar xz --strip-components=1 -C /usr/local/bin "sccache-${SCCACHE_VERSION}-${ARCH}-unknown-linux-musl/sccache" && \
    chmod +x /usr/local/bin/sccache

ENV CC=clang CXX=clang++

WORKDIR /work
CMD ["/bin/bash"]
