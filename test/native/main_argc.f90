! RUN: %flang -fdefault-integer-8 -S -emit-llvm %s -o %t.ll
! RUN: grep "define i32 @main(i32" %t.ll

! Scenario: main keeps the types of C with wide default integers
!   Given a program that builds with -fdefault-integer-8
!   When the compiler writes its main function
!   Then argc has 32 bits, as the C library passes it
program main_argc
  implicit none
  print *, command_argument_count()
end program
