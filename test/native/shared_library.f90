! REQUIRES: linux
! RUN: rm -rf %t && mkdir -p %t && cd %t
! RUN: %flang -fPIC -shared %inputs/say.f90 -o libsay.so
! RUN: %flang %s -L. -lsay -Wl,-rpath,%t -o main && ./main

! Scenario: a shared library writes output, as python extensions do
!   Given a shared library with fortran output
!   When a program links and calls it
!   Then it runs
program main
  call say(7)
end program
