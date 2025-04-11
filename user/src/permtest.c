#include "types.h"
#include "stat.h"
#include "user.h"
#include "fs.h"
#include "fcntl.h"

char buf[512];

void 
testownership(void)
{
  int pid, fd, ret, chownret;

  printf(1, "Testing file ownership\n");

  if ((fd = open("own_test", O_CREATE | O_RDWR)) < 0) {
    printf(1, "Error: Cannot create file\n");
    exit();
  }
  write(fd, "test data", 9);
  close(fd);

  if ((pid = fork()) < 0) {
    printf(1, "Error: Fork failed\n");
    exit();
  }

  if (pid == 0) {
    setuid(1);

    ret = chmod("own_test", PROT_R | PROT_W);
    if (ret < 0) {
      printf(1, "Success: Non-owner chmod prevented\n");
    } else {
      printf(1, "Error: Non-owner chmod succeeded\n");
    }

    exit();
  } else {
    wait();

    chownret = chown("own_test", 1);
    if (chownret < 0) {
      printf(1, "Error: Chown failed\n");
      unlink("own_test");
      exit();
    }

    if ((pid = fork()) < 0) {
      printf(1, "Error: Fork failed\n");
      unlink("own_test");
      exit();
    }

    if (pid == 0) {
      setuid(1);

      ret = chmod("own_test", PROT_R | PROT_W);
      if (ret == 0) {
        printf(1, "Success: Owner chmod worked\n\n");
      } else {
        printf(1, "Error: Owner chmod failed\n\n");
      }

      exit();
    } else {
      wait();
      unlink("own_test");
    }
  }
}

void
testpermissions(void)
{
  int pid, fd, chmodret;

  printf(1, "Testing file permissions\n");

  if ((fd = open("perm_test", O_CREATE | O_RDWR)) < 0) {
    printf(1, "Error: Cannot create file\n");
    exit();
  }
  write(fd, "test data", 9);
  close(fd);

  chmodret = chmod("perm_test", PROT_R);
  if (chmodret < 0) {
    printf(1, "Error: Chmod failed\n");
    unlink("perm_test");
    exit();
  }

  if ((pid = fork()) < 0) {
    printf(1, "Error: Fork failed\n");
    unlink("perm_test");
    exit();
  }

  if (pid == 0) {
    setuid(1);

    if ((fd = open("perm_test", O_RDONLY)) < 0) {
      printf(1, "Error: Read permission denied\n");
    } else {
      printf(1, "Success: Read permission allowed\n");
      close(fd);
    }

    if ((fd = open("perm_test", O_WRONLY)) < 0) {
      printf(1, "Success: Write permission denied\n\n");
    } else {
      printf(1, "Error: Write permission allowed\n\n");
      close(fd);
    }

    exit();
  } else {
    wait();
    unlink("perm_test");
  }
}

int
main(void)
{
  if (getuid() != 0) {
    printf(1, "Error: Tests must run as root (uid 0)\n");
    exit();
  }

  testownership();
  testpermissions();
  printf(1, "Test Complete\n");
  exit();
}