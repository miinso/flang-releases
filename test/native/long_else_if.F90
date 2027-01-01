! RUN: %flang -c %s -o %t.o

! Scenario: a generated source with long chains of branches compiles
!   Given two subroutines, each with 600 else if branches
!   When the compiler works on them in threads of its own
!   Then the stack of a thread is large enough, and an object comes out
#define ONE(n) else if (i == n) then; x = n;
#define TEN(n) ONE(n##0) ONE(n##1) ONE(n##2) ONE(n##3) ONE(n##4) ONE(n##5) ONE(n##6) ONE(n##7) ONE(n##8) ONE(n##9)
#define CHAIN(a) \
  TEN(a##0) TEN(a##1) TEN(a##2) TEN(a##3) TEN(a##4) TEN(a##5) TEN(a##6) TEN(a##7) TEN(a##8) TEN(a##9)
#define BODY \
  if (i == 0) then; x = 0; CHAIN(1) CHAIN(2) CHAIN(3) CHAIN(4) CHAIN(5) CHAIN(6) end if
subroutine first(i, x)
  integer :: i
  real :: x
  BODY
end subroutine
subroutine second(i, x)
  integer :: i
  real :: x
  BODY
end subroutine
