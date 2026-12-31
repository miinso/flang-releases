! macos stops such a program, with the compiler of llvm too
! UNSUPPORTED: darwin
! RUN: rm -rf %t && mkdir -p %t && cd %t
! RUN: %flang %inputs/sums.f90 %s -o host.exe && ./host.exe

! Scenario: an internal procedure as an argument reads a variable of its host
!   Given a procedure that calls its argument, in a file of its own, so nothing is inlined
!   When a program passes it an internal procedure that uses a variable of the program
!   Then the procedure sees the value of that variable
program host
  use sums
  implicit none
  integer, volatile :: factor
  factor = 3
  if (total(scaled, 4) /= 30) error stop 'an internal procedure as an argument reads a wrong value'
contains
  integer function scaled(k)
    integer, intent(in) :: k
    scaled = factor * k
  end function
end program
