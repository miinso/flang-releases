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

# C long, which c_long has to match
case "$os" in
  Linux | Darwin) long=8 ;;
  *) long=4 ;;
esac

cat > native.F90 <<'EOF'
program native
  use, intrinsic :: iso_c_binding, only: c_long, c_sizeof
#ifdef __linux__
  use, intrinsic :: ieee_exceptions
#endif
  implicit none
  integer :: code, stat, unit
  character(len=80) :: msg
  real(8), volatile :: x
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

  ! a log that a second open continues keeps its first lines
  open (newunit=unit, file='log.txt', status='replace')
  write (unit, '(a)') 'first'
  close (unit)
  open (newunit=unit, file='log.txt', position='append')
  write (unit, '(a)') 'second'
  close (unit)
  open (newunit=unit, file='log.txt', status='old')
  read (unit, '(a)', iostat=stat) msg
  if (stat /= 0 .or. msg /= 'first') error stop "position='append' writes over the file"
  read (unit, '(a)', iostat=stat) msg
  if (stat /= 0 .or. msg /= 'second') error stop "position='append' loses its line"
  close (unit)

  ! C long is too short for these on windows and on wasm32
  x = -5.2d0
  if (nint(x, 8) /= -5_8) error stop 'nint is wrong for a negative number'
  x = 3000000000.6d0
  if (nint(x, 8) /= 3000000001_8) error stop 'nint is wrong beyond 32 bits'
  if (c_sizeof(0_c_long) /= LONG_BYTES) error stop 'c_long has another size than the long of C'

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
"$flang" "-DLONG_BYTES=$long" native.F90 -o native
./native

if [ "$os" != Darwin ]; then
  # an internal procedure that reads a variable of its host, as an argument. the
  # caller sits in a file of its own, so nothing gets inlined. macos stops such a
  # program, with the compiler of llvm too
  cat > sums.f90 <<'EOF'
module sums
contains
  integer function total(f, n)
    interface
      integer function f(k)
        integer, intent(in) :: k
      end function
    end interface
    integer, intent(in) :: n
    integer :: k
    total = 0
    do k = 1, n
      total = total + f(k)
    end do
  end function
end module
EOF
  cat > host.f90 <<'EOF'
program host
  use sums
  implicit none
  integer, volatile :: factor
  factor = 3
  if (total(scaled, 4) /= 30) error stop 'an internal procedure as an argument reads a wrong value'
  print *, 'internal procedure as an argument: ok'
contains
  integer function scaled(k)
    integer, intent(in) :: k
    scaled = factor * k
  end function
end program
EOF
  "$flang" sums.f90 host.f90 -o host
  ./host
fi

if [ "$os" = Darwin ]; then
  # the C++ library of macos loses digits of these four, and the compiler took
  # constants from it. a program at run time asks the C library
  cat > inverses.f90 <<'EOF'
program inverses
  implicit none
  integer, parameter :: r8 = kind(0d0)
  integer, parameter :: wide = merge(selected_real_kind(18), r8, selected_real_kind(18) > 0) ! 80 bits on x86_64
  complex, parameter :: z(2) = [(-4655.328125, 3014.640625), (-6e5, 1.0)]
  complex, parameter :: single(8) = [asin(z), acos(z), asinh(z), acosh(z)]
  complex(r8), parameter :: zd(2) = cmplx(z, kind=r8)
  complex(r8), parameter :: double(8) = [asin(zd), acos(zd), asinh(zd), acosh(zd)]
  complex(wide), parameter :: zw(2) = cmplx(z, kind=wide)
  complex(wide), parameter :: long(8) = [asin(zw), acos(zw), asinh(zw), acosh(zw)]
  complex(r8), volatile :: x(2)
  complex(r8) :: right(8)
  x = zd
  right = [asin(x), acos(x), asinh(x), acosh(x)]
  if (.not. all(abs(single - right) < 2e-6_r8 * abs(right))) then
    print *, single
    error stop 'asin of a complex constant, or a relative of it, is wrong in single precision'
  end if
  if (.not. all(abs(double - right) < 4e-15_r8 * abs(right))) then
    print *, double
    error stop 'asin of a complex constant, or a relative of it, is wrong in double precision'
  end if
  if (.not. all(abs(cmplx(long, kind=r8) - right) < 4e-15_r8 * abs(right))) then
    print *, long
    error stop 'asin of a complex constant, or a relative of it, is wrong in the widest precision'
  end if
  print *, 'asin of complex constants: ok'
end program
EOF
  "$flang" inverses.f90 -o inverses
  ./inverses
fi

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
