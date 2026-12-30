! REQUIRES: linux
! RUN: %flang %s -o %t.exe && %t.exe

! Scenario: each function of a wide constant takes the right branch and sign
!   Given points on both sides of the branch cuts and the poles
!   When the same functions fill constants of the widest kind and of double precision
!   Then both kinds agree
#define REALS(k) \
  [log10(real(3, k)), acosh(real(3, k)), asinh(real(-3, k)), atanh(real(-0.5, k)), exp(real([-3.5, 0.25, 9.0], k)), \
   sinh(real([-1.5, 4.0], k)), cosh(real([-1.5, 4.0], k)), tanh(real([-1.5, 4.0], k)), \
   gamma(real([-0.25, -0.5, -1.5, -2.5, 4.5], k)), log_gamma(real([-0.5, 0.25, 9.0], k)), \
   erf(real([-0.75, 2.5], k)), erfc(real([-0.75, 2.5], k)), real([0.75, 3.5], k)**real([-2.25, 5.5], k)]
#define INVERSES(z) asin(z), acos(z), asinh(z), acosh(z)
#define POINTS(k) cmplx([1.0, -2.0, 0.5, -0.25, 3.0], [-2.0, 0.5, 1.5, -0.75, 4.0], k)
#define FAR(k) cmplx([(6000.0, 1.0), (0.25, -6000.0), (-100.0, 0.0)], kind=k)
#define COMPLEXES(k) \
  [exp(POINTS(k)), log(POINTS(k)), sqrt(POINTS(k)), sin(POINTS(k)), cos(POINTS(k)), tan(POINTS(k)), \
   sinh(POINTS(k)), cosh(POINTS(k)), tanh(POINTS(k)), INVERSES(POINTS(k)), atan(POINTS(k)), atanh(POINTS(k)), \
   POINTS(k)**POINTS(k), atan(cmplx([1.0, -0.5], 0.0, k)), atan(cmplx(0.0, [2.0, -3.0], k)), \
   tanh(cmplx([6000.0, -6000.0], 1.0, k)), INVERSES(FAR(k))]
program constants_wide_branches
  implicit none
  integer, parameter :: wide = selected_real_kind(18)
  real(wide), parameter :: r(*) = REALS(wide)
  real(8), parameter :: r8(*) = REALS(8)
  complex(wide), parameter :: z(*) = COMPLEXES(wide)
  complex(8), parameter :: z8(*) = COMPLEXES(8)
  integer :: i
  if (any(abs(r - r8) > 1e-13_8 * abs(r8)) .or. any(abs(z - z8) > 1e-13_8 * abs(z8))) then
    print *, 'real functions:', pack([(i, i = 1, size(r8))], abs(r - r8) > 1e-13_8 * abs(r8))
    print *, 'complex functions:', pack([(i, i = 1, size(z8))], abs(z - z8) > 1e-13_8 * abs(z8))
    error stop 'wide constants are far from the same ones in double precision'
  end if
end program
