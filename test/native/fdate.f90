! RUN: %flang %s -o %t.exe && %t.exe

! Scenario: fdate gives a date
!   Given a blank string
!   When a program calls fdate with it
!   Then the program goes on, and the string has a date
program dates
  implicit none
  character(len=80) :: date
  date = ' '
  call fdate(date)
  if (date == ' ') error stop 'fdate gives no date'
end program
