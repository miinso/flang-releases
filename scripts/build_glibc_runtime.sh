#!/usr/bin/env bash
# builds the fortran runtime of a linux archive against glibc and puts it over the
# one of the musl build in /work/install. runs in an ubuntu:22.04 container.
#
# the compiler is a static musl program, its runtime goes into glibc programs. the
# two C libraries give some functions of one name another meaning (strerror_r), so
# a runtime that saw musl's headers fails in a glibc program.
# 22.04 is what llvm builds its own releases on: headers of glibc 2.38 and later ask
# for functions that older systems do not have
set -euo pipefail

export DEBIAN_FRONTEND=noninteractive
apt-get -qq update
apt-get -qq install -y --no-install-recommends g++ cmake ninja-build python3 > /dev/null

cmake -S /work/llvm-project/runtimes -B /work/build-glibc -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_INSTALL_PREFIX=/work/install \
  -DCMAKE_POSITION_INDEPENDENT_CODE=ON \
  -DCMAKE_Fortran_COMPILER=/work/install/bin/flang \
  -DCMAKE_Fortran_COMPILER_WORKS=yes \
  -DLLVM_DEFAULT_TARGET_TRIPLE="$TARGET_TRIPLE" \
  -DLLVM_ENABLE_RUNTIMES=flang-rt \
  -DLLVM_INCLUDE_TESTS=OFF \
  -DFLANG_RT_INCLUDE_TESTS=OFF
ninja -C /work/build-glibc install

chown -R "$(stat -c %u:%g /work)" /work/build-glibc /work/install
