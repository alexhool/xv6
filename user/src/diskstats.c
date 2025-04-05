#include "types.h"
#include "stat.h"
#include "user.h"

int
main(void)
{
  struct disk_stat dstat;

  report_stats(&dstat);

  printf(1, "Disk data reads: %d\n", dstat.disk_data_read_count);
  printf(1, "Disk inode reads: %d\n", dstat.disk_data_write_count);
  printf(1, "Disk data writes: %d\n", dstat.disk_inode_read_count);
  printf(1, "Disk inode writes: %d\n", dstat.disk_inode_write_count);
  printf(1, "Free blocks on disk: %d\n", dstat.free_blocks);

  exit();
}