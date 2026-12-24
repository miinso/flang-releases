#!/usr/bin/env bash
# compiles, links and runs programs with the install tree on the build host.
# usage: test-native.sh <install dir>
#
# the linux builds run on musl headers and end up in glibc programs, so what the
# runtime asks of the C library is checked here, on a host with glibc
set -euo pipefail

root="$(cd "$1" && pwd)"
flang="$root/bin/flang"
os="$(uname -s)"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
cd "$tmp"

if [ "$os" = Darwin ]; then
  SDKROOT="$(xcrun --show-sdk-path)"
  export SDKROOT
fi

cat > native.F90 <<'EOF'
program native
#ifdef __linux__
  use, intrinsic :: ieee_exceptions
#endif
  implicit none
  integer :: code, stat, unit
  character(len=80) :: msg
#ifdef __linux__
  real, parameter :: j0 = bessel_j0(1.0) ! the compiler asks its own libm
  type(ieee_status_type) :: status
  logical :: flag
#endif

  ! a command that works is no error, with cmdstat= and without
  call execute_command_line('exit 0', exitstat=code, cmdstat=stat)
  if (code /= 0 .or. stat /= 0) error stop 'execute_command_line fails on a good command'
  call execute_command_line('exit 0')
  call execute_command_line('exit 3', exitstat=code, cmdstat=stat)
  if (code /= 3) error stop 'execute_command_line loses the exit code'

  ! the system's own message reaches iomsg=
  msg = ' '
  open (newunit=unit, file='no/such/file', status='old', iostat=stat, iomsg=msg)
  if (stat == 0 .or. msg == ' ') error stop 'open gives no message for a missing file'
  print *, 'iomsg: ', trim(msg)

  msg = ' '
  call fdate(msg)
  if (msg == ' ') error stop 'fdate gives no date'
  print *, 'fdate: ', msg(1:24)

#ifdef __linux__
  if (abs(j0 - 0.7651977) > 1e-6) error stop 'bessel_j0 is wrong in a constant'

  ! status and modes go to the C library
  call ieee_set_flag(ieee_overflow, .true.)
  call ieee_get_status(status)
  call ieee_set_flag(ieee_overflow, .false.)
  call ieee_set_status(status)
  call ieee_get_flag(ieee_overflow, flag)
  if (.not. flag) error stop 'ieee_set_status does not bring the flags back'
  call ieee_set_flag(ieee_all, .false.)
#endif
  print *, 'native program: ok'
end program
EOF
"$flang" native.F90 -o native
./native

# C code that takes fortran arrays needs our header. gcc has one of the same name
# for gfortran's arrays, and takes it without a word when ours is missing
cp "$root"/lib/clang/*/include/ISO_Fortran_binding.h .
case "$os" in
  Linux | Darwin)
    cat > extent.c <<'EOF'
#include <ISO_Fortran_binding.h>
int extent(CFI_cdesc_t *a) {
  if (a->version != CFI_VERSION || a->type != CFI_type_float || a->rank != 1) return -1;
  return (int)a->dim[0].extent;
}
EOF
    cat > array.f90 <<'EOF'
program array
  use, intrinsic :: iso_c_binding
  implicit none
  interface
    integer(c_int) function extent(a) bind(c)
      import :: c_int, c_float
      real(c_float), intent(in) :: a(:)
    end function
  end interface
  real(c_float) :: a(9)
  a = 0
  if (extent(a(1:9:2)) /= 5) error stop 'C reads the array descriptor wrong'
  print *, 'array to C: ok'
end program
EOF
    cc -I. -c extent.c -o extent.o
    "$flang" array.f90 extent.o -o array
    ./array
    ;;
esac

if [ "$os" = Linux ]; then
  # a shared library with fortran i/o, as python extensions are
  cat > say.f90 <<'EOF'
subroutine say(n)
  integer, intent(in) :: n
  print *, 'shared library: ok', n
end subroutine
EOF
  cat > main.f90 <<'EOF'
program main
  call say(7)
end program
EOF
  "$flang" -fPIC -shared say.f90 -o libsay.so
  "$flang" main.f90 -L. -lsay -Wl,-rpath,"$tmp" -o main
  ./main
fi
