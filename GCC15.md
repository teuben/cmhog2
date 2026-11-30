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

## HDF4 linking (hdff.c)

Even with HDF4 installed (Ubuntu `libhdf4-dev` 4.3.1), linking failed with
undefined `dssdims_`, `dssdisc_`, `dssdast_` and `dsadata_`. The packaged
`libdf` has the C DFSD routines but no Fortran interface.

- New file `hdff.c` provides these four Fortran-callable routines as wrappers
  around the C functions (`DFSDsetdims`, `DFSDsetdimscale`, `DFSDsetdatastrs`,
  `DFSDIputdata`). It mimics HDF4's own `dfsdf.c`: it reverses the dimension
  order between Fortran and C, maps dimension number `dim` to
  `rank - dim + 1`, and strips trailing blanks from Fortran strings.
- `Makefile.in`: added `hdff.c` to `COBJ`, and added
  `HDFINC = -I/usr/include/hdf -I/usr/local/include/hdf -Ihdf4/include`
  to the `.c.o` rule. Regenerate `Makefile` with `./config.status`.
- Verified with a small Fortran test, dumped with `hdp dumpsds`: the dimension
  sizes, scales, data layout and label/unit/format/coordsys strings were all
  correct.
- If a `libdf` does include the Fortran interface, `hdff.o` takes precedence
  and does no harm.

## NEMO: building sdsfits (HDF SDS -> FITS)

`mknemo sdsfits` (in `~/NEMO/nemo`) failed with implicit-declaration errors for
`DFSDndatasets`, `DFSDgetdims` and the other DFSD calls. gcc 15 treats these as
errors. There were two causes:

1. NEMO had been configured before HDF4 was installed, so `HDF_INC` and
   `HDF_LIB` were empty in `$NEMOLIB/makedefs`.
2. `sdsfits.c` had `#include <hdf.h>` commented out.

Changes (in the NEMO repository, not cmhog2):

- `src/image/fits/sdsfits.c`: enabled `#include <hdf.h>`.
- `src/image/fits/Makefile`: added `$(HDF_INC)` to the `sdsfits` compile rule.
- `lib/makedefs`: set only the two HDF lines:
  `HDF_INC = -I/usr/include/hdf` and
  `HDF_LIB = -L/usr/lib -L/usr/lib/hdf -ldf -ljpeg -lz`.

The top-level `./configure` was re-run (with `CC=gcc-15 CXX=g++-15`) and now
detects HDF4. Its regenerated `makedefs` and `config.h` were **not** copied into
`lib/` (as `make config_extra` would do), because they also pick up readline,
GSL and the gfortran 15 runtime, which would change how libnemo is built.

Verified: an HDF file written by the `hdff.c` wrappers converts to a correct
3x2 FITS image, with the right axis ranges and data.
