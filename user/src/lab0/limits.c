#include "types.h"
#include "stat.h"
#include "user.h"
#include "fcntl.h"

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
  
  int processes = 3;
  int count = 0;
  while (1) {
    count = processes;
    int pid = fork();
    if (pid == 0) {
      processes++;
    } else if (pid > 0) {
      wait();
      if (processes == count) {
        exit();
      }
    }
    if (processes == count) {
      break;
    }
  }
  printf(1, "Maximum Number of Processes: %d\n", processes);

  // char *name = 0;
  // while (1) {
  //   open(name, O_CREATE);
  //   name++;
  //   printf(1, "Maximum Number of Files Per Directory: %d\n", name);
  // }
  exit();
}