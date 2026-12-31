! RUN: %flang %s -o %t.exe && %t.exe

! Scenario: every element of an array gets a copy of a scalar source
!   Given a value of a derived type with an allocatable component
!   When allocate makes three elements from it with source=
!   Then each element has a copy of its own
program scalar_source
  implicit none
  type polygon
    integer :: sides = 0
    integer, allocatable :: lengths(:)
  end type
  type(polygon) :: one
  type(polygon), allocatable :: many(:)
  integer :: i
  one%sides = 3
  one%lengths = [3, 4, 5]
  allocate (many(3), source=one)
  one%lengths = 0
  do i = 1, 3
    if (many(i)%sides /= 3 .or. sum(many(i)%lengths) /= 12) error stop 'source= gives a wrong element'
  end do
end program
