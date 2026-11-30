#include "cmhog.def"

/*  Check if input is pending on stdin. If so, read it and return

    it to the caller.

  Output:
    msg		Buffer containing the text read from stdin.
*/

#include <stddef.h>
#include <unistd.h>
#include <sys/time.h>
#include <sys/select.h>

/* gfortran passes the hidden CHARACTER length by value as size_t */
int checkin_(int *msg, int *wait, size_t length)
{
  int nfound,i;
  fd_set mask;
  char *q;
  struct timeval timeout;

  if(1) return(0);	/* fake it for now: never allow input */

/* Something to read? */

  FD_ZERO(&mask);
  FD_SET(0,&mask);
  timeout.tv_sec = 0;
  timeout.tv_usec = 0;
  if(*wait)nfound = select(1,&mask,NULL,NULL,&timeout);
  else     nfound = 1;
  if(nfound <= 0)return(0);

/* Do a read of the input, and pack it into an integer array. */

  nfound = (int) read(0,msg,length) - 1;
  if (nfound < 0) return(0);
  q = (char *)msg + nfound;
  for(i=nfound; i < (int)length; i++) *q++ = ' ';
  return(nfound);
}
