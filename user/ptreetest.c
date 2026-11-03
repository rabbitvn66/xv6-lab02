#include "kernel/types.h"
#include "kernel/ptree.h"
#include "user/user.h"

int
main(void)
{
  struct ptreeinfo buf[8];

  printf("max=0:      %d (mong đợi -1)\n", ptree(buf, 0));
  printf("max=-1:     %d (mong đợi -1)\n", ptree(buf, -1));
  printf("buf=0:      %d (mong đợi -1)\n", ptree(0, 5));
  printf("buf rác:    %d (mong đợi -1)\n", ptree((struct ptreeinfo *)0xeaeb0b5b00002f5e, 5));
  printf("max=2:      %d (mong đợi 2)\n", ptree(buf, 2));
  exit(0);
}