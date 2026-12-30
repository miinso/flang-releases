! RUN: %flang %s -o %t.exe && %t.exe %t.log

! Scenario: a log that a second open continues keeps its first lines
!   Given a file with one line
!   When a program opens it with position='append' and writes one more line
!   Then the file has both lines
program append
  implicit none
  character(len=1000) :: path
  character(len=80) :: line
  integer :: unit, stat

  call get_command_argument(1, path)
  open (newunit=unit, file=path, status='replace')
  write (unit, '(a)') 'first'
  close (unit)

  open (newunit=unit, file=path, position='append')
  write (unit, '(a)') 'second'
  close (unit)

  open (newunit=unit, file=path, status='old')
  read (unit, '(a)', iostat=stat) line
  if (stat /= 0 .or. line /= 'first') error stop "position='append' writes over the file"
  read (unit, '(a)', iostat=stat) line
  if (stat /= 0 .or. line /= 'second') error stop "position='append' loses its line"
end program
