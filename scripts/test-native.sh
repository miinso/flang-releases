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
! the same constants in two kinds: a function on the wrong branch, or without its
! sign, shows up next to the one of double precision
#define REALS(k) \
  [log10(real(3, k)), acosh(real(3, k)), asinh(real(-3, k)), atanh(real(-0.5, k)), exp(real([-3.5, 0.25, 9.0], k)), \
   sinh(real([-1.5, 4.0], k)), cosh(real([-1.5, 4.0], k)), tanh(real([-1.5, 4.0], k)), \
   gamma(real([-0.25, -0.5, -1.5, -2.5, 4.5], k)), log_gamma(real([-0.5, 0.25, 9.0], k)), \
   erf(real([-0.75, 2.5], k)), erfc(real([-0.75, 2.5], k)), real([0.75, 3.5], k)**real([-2.25, 5.5], k)]
#define FAR [(6000.0, 1.0), (0.25, -6000.0), (-100.0, 0.0)]
#define INVERSES(z) asin(z), acos(z), asinh(z), acosh(z)
#define POINTS(k) cmplx([1.0, -2.0, 0.5, -0.25, 3.0], [-2.0, 0.5, 1.5, -0.75, 4.0], k)
#define COMPLEXES(k) \
  [exp(POINTS(k)), log(POINTS(k)), sqrt(POINTS(k)), sin(POINTS(k)), cos(POINTS(k)), tan(POINTS(k)), \
   sinh(POINTS(k)), cosh(POINTS(k)), tanh(POINTS(k)), asin(POINTS(k)), acos(POINTS(k)), atan(POINTS(k)), \
   asinh(POINTS(k)), acosh(POINTS(k)), atanh(POINTS(k)), POINTS(k)**POINTS(k), atan(cmplx([1.0, -0.5], 0.0, k)), \
   atan(cmplx(0.0, [2.0, -3.0], k)), tanh(cmplx([6000.0, -6000.0], 1.0, k)), INVERSES(cmplx(FAR, kind=k))]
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
  ! the compiler computes constants with its own libm
  real, parameter :: j0 = bessel_j0(1.0)
  ! 80 bits on x86_64, 128 on arm64
  integer, parameter :: wide = selected_real_kind(18)
  real(wide), parameter :: r(6) = [ &
    log(2._wide), exp(1._wide), 2._wide**0.7_wide, gamma(0.3_wide), erf(0.4_wide), sinh(1._wide)]
  complex(wide), parameter :: z(3) = [exp((1._wide, 2._wide)), log((3._wide, 4._wide)), sin((1._wide, 2._wide))]
  real(wide), parameter :: right(12) = [ &
    0.6931471805599453094172321214581765680755_wide, 2.718281828459045235360287471352662497757_wide, &
    1.624504792712471045219418765550563302570_wide, 2.991568987687590628312516515904917791113_wide, &
    0.4283923550466684551036038453201724441219_wide, 1.175201193643801456882381850595600815156_wide, &
    -1.131204383756813638431255255510794710629_wide, 2.471726672004818927616930893551664532736_wide, &
    1.609437912434100374600759333226187639526_wide, 0.9272952180016122324285124629224288040571_wide, &
    3.165778513216168146740734617191905538379_wide, 1.959601041421605897070352049989358278436_wide]
  real(wide), parameter :: folded(12) = [r, real(z(1)), aimag(z(1)), real(z(2)), aimag(z(2)), real(z(3)), aimag(z(3))]
  real(wide), parameter :: wide_reals(*) = REALS(wide)
  real(8), parameter :: double_reals(*) = REALS(8)
  complex(wide), parameter :: wide_complexes(*) = COMPLEXES(wide)
  complex(8), parameter :: double_complexes(*) = COMPLEXES(8)
  integer, parameter :: factorial = int(gamma(6._wide))
  complex, parameter :: inverses(*) = [INVERSES(FAR)]
  complex, volatile :: far_points(3) = FAR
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

  if (any(abs(folded / right - 1) > 8 * epsilon(right))) then
    print *, 'errors of wide constants, in units of epsilon:', real(abs(folded / right - 1) / epsilon(right))
    error stop 'wide constants have too few right digits'
  end if
  if (any(abs(wide_reals - double_reals) > 1e-13_8 * abs(double_reals)) .or. &
      any(abs(wide_complexes - double_complexes) > 1e-13_8 * abs(double_complexes))) then
    print *, pack([(stat, stat = 1, size(double_reals))], abs(wide_reals - double_reals) > 1e-13_8 * abs(double_reals))
    print *, pack([(stat, stat = 1, size(double_complexes))], abs(wide_complexes - double_complexes) > 1e-13_8 * abs(double_complexes))
    error stop 'wide constants are far from the same ones in double precision'
  end if
  if (.not. all(abs(inverses - [INVERSES(far_points)]) < 1e-5)) then
    print *, inverses
    error stop 'asin of a complex constant, or a relative of it, is far from its value at run time'
  end if
  if (factorial /= 120) error stop 'gamma of a whole number is not whole in a wide constant'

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

# a kind that a platform lacks becomes double
cat > tangents.F90 <<'EOF'
! Scenario: atan, tan and log of a complex constant and of a variable agree
!   Given points where a textbook formula loses its digits: next to 0 for atan and atanh,
!     next to a pole for tan and tanh, next to the circle of radius 1 for log
!   When a constant and a variable take them
!   Then both give the same value, up to the last digits
program constants_tangents
  implicit none
  integer, parameter :: r8 = kind(0d0)
  integer, parameter :: k = merge(selected_real_kind(DIGITS), r8, selected_real_kind(DIGITS) > 0)
  ! each kind has these numbers without rounding. the first is 2**-12 below pi/2: much closer,
  ! real(10) shows the rounding of the pi that an Intel processor has built in
  real(k), parameter :: pole = 1.570556640625_k, tiny = 2._k**(-30), small = 2._k**(-12)
  complex(k), parameter :: z(5) = [cmplx(tiny, -tiny / 8, k), cmplx(-tiny / 8, tiny, k), cmplx(pole, tiny, k), &
    cmplx(tiny, pole, k), cmplx(1 - small / 16, small, k)]
  complex(k), parameter :: folded(5) = [atan(z(1)), atanh(z(2)), tan(z(3)), tanh(z(4)), log(z(5))]
  real(r8), parameter :: tolerance = 20 * max(real(epsilon(1._k), r8), epsilon(1._r8))
  complex(r8), volatile :: x(5)
  complex(r8) :: right(5)
  x = cmplx(z, kind=r8)
  right = [atan(x(1)), atanh(x(2)), tan(x(3)), tanh(x(4)), log(x(5))]
  if (.not. all(abs(cmplx(folded, kind=r8) - right) <= tolerance * abs(right))) then
    print *, 'constants', folded
    print *, 'variables', right
    error stop 'atan, tan or log of a complex constant is far from its value at run time'
  end if
end program
EOF
for digits in 6 15 18; do
  "$flang" -DDIGITS=$digits tangents.F90 -o tangents
  ./tangents
done
echo ' atan, tan and log of complex constants: ok'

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
