/*
 *  hdff.c:  minimal Fortran bindings for the HDF4 DFSD routines used by hdfall.src
 *
 *  Some HDF4 builds (e.g. Debian/Ubuntu libhdf4-dev 4.3.x) ship libdf without the
 *  Fortran interface, so dssdims_, dssdisc_, dssdast_, dsadata_ are missing at link
 *  time. These wrappers mimic the originals in HDF4's hdf/src/dfsdf.c:
 *    - dimension sizes are reversed (Fortran column-major -> C row-major)
 *    - dimension numbers are mapped as cdim = rank - dim + 1
 *    - Fortran strings are copied and trailing blanks removed
 *  gfortran passes the hidden CHARACTER lengths by value (size_t) after the
 *  regular arguments.
 *
 *  If your libdf does have the Fortran interface, these definitions are harmless:
 *  the linker uses the ones in hdff.o and skips the library copies.
 */

#include <stdlib.h>
#include <string.h>
#include <stddef.h>

#include <hdf.h>

#define MAXRANK 32

/* internal libdf routines, exported but not in the public headers */
extern intn DFSDIgetwrank(intn *rank);
extern intn DFSDIputdata(const char *filename, intn rank, int32 *dimsizes,
                         void *data, intn accmode, intn isfortran);

/* copy a Fortran string into a new C string, stripping trailing blanks */
static char *f2cstring(const char *s, size_t len)
{
  char *c;

  while (len > 0 && s[len-1] == ' ') len--;
  c = (char *) malloc(len + 1);
  if (c == NULL) return NULL;
  memcpy(c, s, len);
  c[len] = '\0';
  return c;
}

static int reverse_dims(int rank, const int *fdims, int32 *cdims)
{
  int i;

  if (rank < 1 || rank > MAXRANK) return -1;
  for (i = 0; i < rank; i++)
    cdims[i] = fdims[rank - 1 - i];
  return 0;
}

/*  ret = dssdims(rank, dimsizes) */
int dssdims_(int *rank, int *dimsizes)
{
  int32 cdims[MAXRANK];

  if (reverse_dims(*rank, dimsizes, cdims) < 0) return FAIL;
  return DFSDsetdims((intn) *rank, cdims);
}

/*  ret = dssdisc(dim, dimsize, scale) */
int dssdisc_(int *dim, int *dimsize, void *scale)
{
  intn rank;

  if (DFSDIgetwrank(&rank) < 0) return FAIL;
  if (*dim < 1 || *dim > rank) return FAIL;
  return DFSDsetdimscale((intn)(rank - *dim + 1), (int32) *dimsize, scale);
}

/*  ret = dssdast(label, unit, format, coordsys) */
int dssdast_(char *label, char *unit, char *format, char *coordsys,
             size_t llen, size_t ulen, size_t flen, size_t clen)
{
  char *l = f2cstring(label, llen);
  char *u = f2cstring(unit, ulen);
  char *f = f2cstring(format, flen);
  char *c = f2cstring(coordsys, clen);
  int ret = FAIL;

  if (l && u && f && c)
    ret = DFSDsetdatastrs(l, u, f, c);
  free(l); free(u); free(f); free(c);
  return ret;
}

/*  ret = dsadata(filename, rank, dimsizes, data) */
int dsadata_(char *filename, int *rank, int *dimsizes, void *data, size_t fnlen)
{
  int32 cdims[MAXRANK];
  char *fn;
  int ret;

  if (reverse_dims(*rank, dimsizes, cdims) < 0) return FAIL;
  fn = f2cstring(filename, fnlen);
  if (fn == NULL) return FAIL;
  ret = DFSDIputdata(fn, (intn) *rank, cdims, data, DFACC_WRITE, 1);
  free(fn);
  return ret;
}
