! single and double precision, and the widest kind that has these functions. the right
! values are written out: at run time, the C library of windows gives asin((-100., 0.))
! an imaginary part of zero
! RUN: %flang -DDIGITS=6 %s -o %t.exe && %t.exe
! RUN: %flang -DDIGITS=15 %s -o %t.exe && %t.exe
! RUN: %if !windows %{ %flang -DDIGITS=18 %s -o %t.exe && %t.exe %}

! Scenario: a complex constant on a branch cut takes the side that its zero names
!   Given the point -100, with an imaginary part of 0 and of -0
!   When asin and its relatives take it in a constant
!   Then the imaginary part changes its sign with the zero
program constants_branch_cut
  implicit none
  integer, parameter :: r8 = kind(0d0)
  integer, parameter :: k = merge(selected_real_kind(DIGITS), r8, selected_real_kind(DIGITS) > 0)
  complex(k), parameter :: above = (-100._k, 0._k), below = (-100._k, -0._k)
  complex(k), parameter :: folded(4) = [asin(above), acos(above), asinh(above), acosh(above)]
  complex(k), parameter :: mirrored(4) = [asin(below), acos(below), asinh(below), acosh(below)]
  complex(r8), parameter :: right(4) = [ &
    (-1.5707963267948966_r8, 5.2982923656104846_r8), (3.1415926535897932_r8, -5.2982923656104846_r8), &
    (-5.2983423656105888_r8, 0._r8), (5.2982923656104846_r8, 3.1415926535897932_r8)]
  real(r8), parameter :: tolerance = 20 * max(real(epsilon(1._k), r8), epsilon(1._r8))
  if (.not. all(abs(cmplx(folded, kind=r8) - right) <= tolerance * abs(right))) then
    print *, folded
    error stop 'a constant above the branch cut is wrong'
  end if
  if (.not. all(abs(cmplx(mirrored, kind=r8) - conjg(right)) <= tolerance * abs(right))) then
    print *, mirrored
    error stop 'a constant below the branch cut is wrong'
  end if
end program
