! REQUIRES: linux
! RUN: %flang %s -o %t.exe && %t.exe

! Scenario: a bessel function in a constant
!   Given a compiler that computes constants with its own C library
!   When a constant holds bessel_j0(1.0)
!   Then it compiles, and its value is right
program constants_bessel
  implicit none
  real, parameter :: j0 = bessel_j0(1.0)
  if (abs(j0 - 0.7651977) > 1e-6) error stop 'bessel_j0 is wrong in a constant'
end program
