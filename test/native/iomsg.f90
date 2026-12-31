! RUN: %flang %s -o %t.exe && %t.exe

! Scenario: the message of the system reaches iomsg=
!   Given a file that does not exist
!   When a program opens it with iostat= and iomsg=
!   Then both say so
program messages
  implicit none
  character(len=80) :: message
  integer :: unit, stat
  message = ' '
  open (newunit=unit, file='no/such/file', status='old', iostat=stat, iomsg=message)
  if (stat == 0 .or. message == ' ') error stop 'open gives no message for a missing file'
end program
