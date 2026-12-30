! our header goes into a folder of its own: gcc has one of the same name for the
! arrays of gfortran, and takes it without a word when ours is missing
! UNSUPPORTED: windows
! RUN: rm -rf %t && mkdir -p %t && cp %resources/*/include/ISO_Fortran_binding.h %t
! RUN: %cc -I%t -c %inputs/extent.c -o %t/extent.o
! RUN: %flang %s %t/extent.o -o %t/array && %t/array

! Scenario: C reads the descriptor of a fortran array
!   Given a C function that takes an assumed-shape array
!   When fortran passes every second element of nine
!   Then C sees five elements
program array_to_c
  use, intrinsic :: iso_c_binding
  implicit none
  interface
    integer(c_int) function extent(a) bind(c)
      import :: c_int, c_float
      real(c_float), intent(in) :: a(:)
    end function
  end interface
  real(c_float) :: a(9)
  a = 0
  if (extent(a(1:9:2)) /= 5) error stop 'C reads the array descriptor wrong'
end program
