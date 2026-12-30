! RUN: %flang %s -o %t.exe && %t.exe

! Scenario: a command that works is no error, and one that fails gives its code
!   Given commands that end with 0 and with 3
!   When a program runs them, with cmdstat= and without
!   Then it goes on, and sees 0 and 3
program commands
  implicit none
  integer :: code, stat
  call execute_command_line('exit 0', exitstat=code, cmdstat=stat)
  if (code /= 0 .or. stat /= 0) error stop 'execute_command_line fails on a good command'
  call execute_command_line('exit 0')
  call execute_command_line('exit 3', exitstat=code, cmdstat=stat)
  if (code /= 3) error stop 'execute_command_line loses the exit code'
end program
