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
  
  int processes = 3;    // Since the process limit, as defined by NPROC, is 64
  int limit = 0;        // and my code can spawn 61 child processes, I added 3
  while (1) {           // to represent the processes already running.
    limit = processes;
    int pid = fork();   // The loop recursively creates child processes until
    if (pid == 0) {     // no more can be created and counts the number.
      processes++;
    } else if (pid > 0) {
      wait();
      if (processes == limit) {
        exit();
      }
    }
    if (processes == limit) {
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