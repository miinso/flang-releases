! RUN: %compile_c %inputs/sum_longs.c %object%t.obj
! RUN: %flang %s %t.obj -o %t.exe && %t.exe

! Scenario: c_long has the size of long in C
!   Given a C function that sums an array of long, 4 bytes on windows and 8 elsewhere
!   When a program passes it an array of integer(c_long)
!   Then the sum is right
program c_long_size
  use, intrinsic :: iso_c_binding, only: c_int, c_long
  implicit none
  interface
    integer(c_long) function sum_longs(a, n) bind(c)
      import :: c_int, c_long
      integer(c_long), intent(in) :: a(*)
      integer(c_int), value :: n
    end function
  end interface
  integer(c_long) :: numbers(4) = [1, 20, 300, 4000]
  if (sum_longs(numbers, 4_c_int) /= 4321) error stop 'c_long has another size than the long of C'
end program
