#include "types.h"
#include "stat.h"
#include "user.h"
#include "fcntl.h"

int fd;
char buf[12];
int
main(int argc, char *argv[])
{
  fd = open("tmp.txt", O_CREATE|O_WRONLY);
  write(fd, "Hello World!", 12);
  close(fd);
  fd = open("tmp.txt", O_RDONLY);
  read(fd, buf, 12);
  printf(1, "%s\n", buf);
  exit();
}