! REQUIRES: linux
! RUN: env MIMALLOC_VERBOSE=1 %flang --version 2>&1 | grep 'mimalloc: secure level: 0'

! Scenario: the linux compiler does not wait for the allocator of musl
!   Given a compiler with musl in it
!   When it starts
!   Then mimalloc hands out its memory, in the variant without extra checks
