#include "cmhog.def"

#include <stdlib.h>
#include <string.h>

/**********************************************************************/
void bcdflt_(int *in, float *x, int *ioff, int *n)
/*
  Convert a character string into a floating point number.
----------------------------------------------------------------------*/
{
  char buf[81];
  int len = *n;

  if (len < 0) len = 0;
  if (len > (int)sizeof(buf) - 1) len = sizeof(buf) - 1;
  strncpy(buf, (char *)in + *ioff, len);
  buf[len] = '\0';
  *x = (float) atof(buf);
}
