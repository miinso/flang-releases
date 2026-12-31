# Patches

Each folder holds our changes to one LLVM line. CI applies them in the order of their names. Folder `20` has the wasm32 patch alone: LLVM 20 has most faults of the table too, and we make no new build of it.

| File | What happens without it | Upstream |
| --- | --- | --- |
| `wasm32-*.patch` | wasm32 objects take the sizes of the 64-bit host | nothing yet |
| `windows-c-long.patch` | Windows: `c_long` has 8 bytes, C `long` has 4 | [#172034](https://github.com/llvm/llvm-project/pull/172034), in LLVM 23 |
| `flang-rt-windows-append.patch` | Windows: `open(position='append')` writes over the start of the file | [#186144](https://github.com/llvm/llvm-project/pull/186144), in LLVM 23 |
| `flang-nint-llround.patch` | Windows: `nint(x, 8)` is wrong for negative numbers and beyond 32 bits. wasm32: a module with it does not load | [#224580](https://github.com/llvm/llvm-project/pull/224580), open |
| `flang-windows-internal-procedures.patch` | Windows: a program crashes when it passes an internal procedure that reads a variable of its host | nothing yet. LLVM 23 has `-fsafe-trampoline`, off by default |
| `llvm-executable-stack.patch` | Linux on ARM64, and on x86_64 with a new linker: the crash of the row above | [#151754](https://github.com/llvm/llvm-project/pull/151754), in LLVM 22 |
| `flang-rt-scalar-source-descriptor.patch` | `allocate(array, source=scalar)` of a derived type reads a descriptor that is cut short | [#155715](https://github.com/llvm/llvm-project/pull/155715), in LLVM 22 |
| `main-argc-c-int.patch` | `-fdefault-integer-8` gives `main` an `argc` of 64 bits | nothing yet |
| `flang-rt-fdate.patch` | macOS: `fdate` ends the program | nothing yet |
| `flang-complex-constants.patch` | macOS: `asin`, `acos`, `atan`, their hyperbolic relatives, `tan`, `tanh` and `log` of a complex constant lose digits, up to all of them, and can end in an infinity | [#99677](https://github.com/llvm/llvm-project/pull/99677) for libc++, open, without `acos`, `tan`, `tanh` and `log` |
| `flang-bessel-folding.patch`, `flang-ieee-status.patch` | Linux: Bessel functions in constants, `ieee_get_status` and three others do not compile, because we build with musl's headers | nothing yet, a glibc build does not have it |

A patch goes when the LLVM version of its folder has the fix.

## Known and not fixed

- macOS: the crash with internal procedures of the table above. The official compiler has it too.
- Linux: such a program needs an executable stack, as one of gfortran does. GNU `ld` sees to it. With `lld` the link needs `-Wl,-z,execstack`: `lld` 21 stops without it, and an older one gives a program that crashes.
- Linux: `dlopen` of glibc 2.41 and later refuses a shared library that passes such a procedure, also one of gfortran. A program that links with the library runs.
- Windows: `close(unit, status='delete')` leaves the file.
- Windows: `asin` of a complex number loses its imaginary part at run time when the number is real and beyond 1 or -1. `asinh` loses the real part on the imaginary axis. The C library of Microsoft does it, and constants are right.
- Windows: `date_and_time` gives blanks, "not available" in the words of the standard. LLVM 23 fills them in.
- wasm32: a loop over `integer(8)` numbers beyond 32 bits runs with wrong numbers.
- wasm32: the compiler stops when a program passes an internal procedure that reads a variable of its host.
