#include "types.h"
#include "stat.h"
#include "user.h"

#define PGSIZE 4096  // 4K Page size

int
main(int argc, char *argv[])
{
  int mem = 0;
  char *valid = "T";
  while (valid != (char*) -1) {
    valid = sbrk(PGSIZE);
    mem += PGSIZE;
  }
  sbrk(-(mem-PGSIZE));
  printf(1, "Maximum Memory Size: 0x%x\n", mem);
  exit();
}