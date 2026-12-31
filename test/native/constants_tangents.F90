! single and double precision, and the widest kind that has these functions
! RUN: %flang -DDIGITS=6 %s -o %t.exe && %t.exe
! RUN: %flang -DDIGITS=15 %s -o %t.exe && %t.exe
! RUN: %if !windows %{ %flang -DDIGITS=18 %s -o %t.exe && %t.exe %}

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
