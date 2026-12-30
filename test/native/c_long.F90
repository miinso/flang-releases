! RUN: %flang -DLONG_BYTES=%c_long_bytes %s -o %t.exe && %t.exe

! Scenario: c_long has the size of long in C
!   Given a host whose C compiler gives long 4 bytes on windows and 8 elsewhere
!   When a program asks for the size of an integer(c_long)
!   Then it gets the same number
program c_long_size
  use, intrinsic :: iso_c_binding, only: c_long, c_sizeof
  implicit none
  if (c_sizeof(0_c_long) /= LONG_BYTES) error stop 'c_long has another size than the long of C'
end program
