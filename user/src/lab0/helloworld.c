#include "types.h"
#include "stat.h"
#include "user.h"
#include "fcntl.h"

int
main(int argc, char *argv[])
{
  char buf[13];
  int fd = open("tmp", O_CREATE | O_WRONLY);
  write(fd, "Hello World!", 13);
  close(fd);
  fd = open("tmp", O_RDONLY);
  read(fd, buf, 13);
  printf(1, "%s\n", buf);
  exit();
}