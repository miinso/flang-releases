! flang has ieee_get_status with glibc only. elsewhere it stops, and says so
! REQUIRES: linux
! RUN: %flang %s -o %t.exe && %t.exe

! Scenario: ieee_set_status brings the flags back
!   Given a status that a program saved with the overflow flag up
!   When it lowers the flag and sets the status again
!   Then the flag is up
program saved_status
  use, intrinsic :: ieee_exceptions
  implicit none
  type(ieee_status_type) :: status
  logical :: flag
  call ieee_set_flag(ieee_overflow, .true.)
  call ieee_get_status(status)
  call ieee_set_flag(ieee_overflow, .false.)
  call ieee_set_status(status)
  call ieee_get_flag(ieee_overflow, flag)
  if (.not. flag) error stop 'ieee_set_status does not bring the flags back'
  call ieee_set_flag(ieee_all, .false.)
end program
