#include "types.h"
#include "stat.h"
#include "user.h"
#include "fcntl.h"

char buf[512];
struct disk_stat dstat;

int
main(void)
{
  int fd, i, j, errors = 0;
  int blocks = 16384;  // 8MB

  // Write 8MB
  printf(1, "Creating 8MB File\n");

  fd = open("largefile", O_CREATE | O_WRONLY);
  if (fd < 0) {
    printf(1, "Error: Cannot create file\n");
    exit();
  }

  for (i = 0; i < blocks; i++) {
    for (j = 0; j < sizeof(buf); j++) {
      buf[j] = (char)i;  // char rollover
    }
    if (write(fd, buf, sizeof(buf)) != sizeof(buf)) {
      printf(1, "Error: Write failed at block %d\n", i);
      close(fd);
      exit();
    }
    if (i % 1024 == 0) {
      report_stats(&dstat);
      printf(1, "Wrote %d blocks | Free blocks: %d\n", i, dstat.free_blocks);
    }
  }
  close(fd);
  printf(1, "Success: Wrote %d blocks (%d bytes)\n", blocks, blocks * sizeof(buf));

  // Read 8MB
  printf(1, "\nVerifying File\n");

  fd = open("largefile", O_RDONLY);
  if (fd < 0) {
    printf(1, "Error: Cannot open file\n");
    exit();
  }

  for (i = 0; i < blocks; i++) {
    if (read(fd, buf, sizeof(buf)) != sizeof(buf)) {
      printf(1, "Error: Read failed at block %d\n", i);
      close(fd);
      exit();
    }
    for (j = 0; j < sizeof(buf); j++) {
      if (buf[j] != (char)i) {
        printf(1, "Error: Block %d, byte %d wrong | Expected: %d, Actual: %d\n", i, j, (char)i, buf[j]);
        errors++;
      }
    }
  }

  if (errors == 0) {
    printf(1, "Success: File verified\n");
  }

  close(fd);
  printf(1, "\nTest Complete\n");
  exit();
}