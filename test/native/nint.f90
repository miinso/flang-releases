! RUN: %flang %s -o %t.exe && %t.exe

! Scenario: nint gives a 64-bit result where C long has 32 bits
!   Given a negative number and one beyond 32 bits
!   When nint rounds them to an integer(8)
!   Then both results are right
program rounding
  implicit none
  real(8), volatile :: x
  real(4), volatile :: single
  x = -5.2d0
  if (nint(x, 8) /= -5_8) error stop 'nint is wrong for a negative number'
  x = 3000000000.6d0
  if (nint(x, 8) /= 3000000001_8) error stop 'nint is wrong beyond 32 bits'
  single = -5.2
  if (nint(single, 8) /= -5_8) error stop 'nint of a real(4) is wrong for a negative number'
  single = 3e9
  if (nint(single, 8) /= 3000000000_8) error stop 'nint of a real(4) is wrong beyond 32 bits'
end program
