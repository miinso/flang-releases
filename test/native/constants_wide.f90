! REQUIRES: linux
! RUN: %flang %s -o %t.exe && %t.exe

! Scenario: a constant of the widest kind has all its digits
!   Given a compiler that computes constants with its own C library
!   When constants of 80 bits on x86_64, and of 128 bits on arm64, hold math functions
!   Then their values are right to the last digits
program constants_wide
  implicit none
  integer, parameter :: wide = selected_real_kind(18)
  real(wide), parameter :: r(6) = [ &
    log(2._wide), exp(1._wide), 2._wide**0.7_wide, gamma(0.3_wide), erf(0.4_wide), sinh(1._wide)]
  complex(wide), parameter :: z(3) = [exp((1._wide, 2._wide)), log((3._wide, 4._wide)), sin((1._wide, 2._wide))]
  real(wide), parameter :: right(12) = [ &
    0.6931471805599453094172321214581765680755_wide, 2.718281828459045235360287471352662497757_wide, &
    1.624504792712471045219418765550563302570_wide, 2.991568987687590628312516515904917791113_wide, &
    0.4283923550466684551036038453201724441219_wide, 1.175201193643801456882381850595600815156_wide, &
    -1.131204383756813638431255255510794710629_wide, 2.471726672004818927616930893551664532736_wide, &
    1.609437912434100374600759333226187639526_wide, 0.9272952180016122324285124629224288040571_wide, &
    3.165778513216168146740734617191905538379_wide, 1.959601041421605897070352049989358278436_wide]
  real(wide), parameter :: folded(12) = [r, real(z(1)), aimag(z(1)), real(z(2)), aimag(z(2)), real(z(3)), aimag(z(3))]
  integer, parameter :: factorial = int(gamma(6._wide))
  if (any(abs(folded / right - 1) > 8 * epsilon(right))) then
    print *, 'errors in units of epsilon:', real(abs(folded / right - 1) / epsilon(right))
    error stop 'wide constants have too few right digits'
  end if
  if (factorial /= 120) error stop 'gamma of a whole number is not whole in a wide constant'
end program
