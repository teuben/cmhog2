# C source fixes for gcc 15

gcc 15 compiles C as C23 by default (`-std=gnu23`). C23 turns several old
K&R-era idioms into hard errors:

- implicit `int` return types,
- calling a function that has not been declared,
- `double atof();` now means "takes no arguments",
- passing a pointer of the wrong type, such as `int*` where `fd_set*` is expected.

Tested with gcc 15.2.0 (Ubuntu 15.2.0-16ubuntu1). `bcdflt.c`, `checkin.c` and
`runcmhog.c` now compile cleanly with `-Wall`. `grid.c` was not compiled,
because it needs NEMO.

## bcdflt.c

- Changed to a modern function definition:
  `void bcdflt_(int *in, float *x, int *ioff, int *n)`.
- Added `<stdlib.h>` and `<string.h>`, and removed the `double atof();`
  declaration (in C23 it conflicts with calling `atof(buf)`).
- **Bug fix:** the copied buffer was never NUL-terminated, so `atof` could read
  leftover bytes past the number. The buffer is now terminated, and the length
  is clamped to 80 characters, which matches `character*80 msg` in `intchk.src`.
- `float *x` is still correct: Fortran `real` is 4 bytes, because the Makefile
  doesn't use `-fdefault-real-8`.

## checkin.c (UNIX branch only; the UNICOS branch is never compiled and is unchanged)

- `select()` now gets a proper `fd_set` (`FD_ZERO`/`FD_SET`) instead of an
  `int*`.
- Added `<unistd.h>` (for `read`), `<sys/select.h>` and `<stddef.h>`.
- Changed to a modern function definition:
  `int checkin_(int *msg, int *wait, size_t length)`. The hidden length of a
  Fortran CHARACTER argument is `size_t`, which is what gfortran passes.
- It now returns 0 when `select` or `read` fails, instead of writing at a
  negative offset.
- None of this code runs in practice, because the early `if(1) return(0);` is
  still there.

## runcmhog.c

- Added `<stdlib.h>` (for `malloc`, `exit`, `system`).
- Added declarations at the top for all helper functions. `usage`,
  `read_namelist`, `patch_namelist`, `strinsert`, `goto_rundir`,
  `write_namelist` and `run_program` are now `static void`, and `haskey` is
  `static`.
- Removed `extern int errno;`, which is wrong alongside `<errno.h>`.
- Fixed the disabled (`#else`) `execlp` call to
  `execlp(exe, exe, (char *)NULL)`.
- Built on its own; `runcmhog -h` prints its usage message.

## grid.c

- `nemo_main()` became `void nemo_main(void)`.
- Not compiled here, because it needs NEMO (`nemo.h`). It's built only by
  `make grid`.

## Remaining build issue (unrelated to gcc 15)

`make cmhog` now compiles every source file, but the final link fails with
`cannot find -ldf` because the HDF4 library isn't installed. Install HDF4, or
use the local HDF4 compile option added in commit `c1029b2`.
