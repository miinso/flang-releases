module sums
contains
  integer function total(f, n)
    interface
      integer function f(k)
        integer, intent(in) :: k
      end function
    end interface
    integer, intent(in) :: n
    integer :: k
    total = 0
    do k = 1, n
      total = total + f(k)
    end do
  end function
end module
