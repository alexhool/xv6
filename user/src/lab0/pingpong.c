#include "types.h"
#include "stat.h"
#include "user.h"

// int
// main(int argc, char *argv[])
// {
//   int pPid = getpid();
//   int cPid = fork();
//   if (cPid == 0) {
//     printf(1, "child: received ping from %d\n", pPid);
//     exit();
//   }
//   wait();
//   printf(1, "parent: received pong from %d\n", cPid);
//   exit();
// }

int
main(int argc, char *argv[])
{
  char buf[1];
  int p[2];
  pipe(p);
  char pid = getpid() + '0';
  write(p[1], (char*) &pid, 1);
  if (fork() == 0) {
    read(p[0], buf, 1);
    printf(1, "child: received ping from %s\n", buf);
    pid = getpid() + '0';
    write(p[1], (char*) &pid, 1);
    exit();
  }
  wait();
  read(p[0], buf, 1);
  printf(1, "parent: received pong from %s\n", buf);
  exit();
}