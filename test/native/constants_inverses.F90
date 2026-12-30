! single and double precision, and the widest kind that has these functions
! RUN: %flang -DDIGITS=6 %s -o %t.exe && %t.exe
! RUN: %flang -DDIGITS=15 %s -o %t.exe && %t.exe
! RUN: %if !windows %{ %flang -DDIGITS=18 %s -o %t.exe && %t.exe %}

! Scenario: asin of a complex constant and of a variable agree
!   Given a point where a textbook formula loses half of the digits
!   When asin, acos, asinh and acosh take it as a constant and as a variable
!   Then both give the same value, up to the last digits
program constants_inverses
  implicit none
  integer, parameter :: r8 = kind(0d0)
  integer, parameter :: k = merge(selected_real_kind(DIGITS), r8, selected_real_kind(DIGITS) > 0)
  complex(k), parameter :: z(4) = [(-4655.328125_k, 3014.640625_k), (-6e5_k, 1._k), (6000._k, 1._k), (0.25_k, -6000._k)]
  complex(k), parameter :: folded(16) = [asin(z), acos(z), asinh(z), acosh(z)]
  real(r8), parameter :: tolerance = 20 * max(real(epsilon(1._k), r8), epsilon(1._r8))
  complex(r8), volatile :: x(4)
  complex(r8) :: right(16)
  x = cmplx(z, kind=r8)
  right = [asin(x), acos(x), asinh(x), acosh(x)]
  if (.not. all(abs(cmplx(folded, kind=r8) - right) <= tolerance * abs(right))) then
    print *, folded
    error stop 'asin of a complex constant, or a relative of it, is far from its value at run time'
  end if
end program
