#include "lab4_ag.h"
#include "defs.h"
#include "param.h"
#include "spinlock.h"
#include "sleeplock.h"
#include "fs.h"
#include "buf.h"

static int disk_data_read_count = 0;
static int disk_data_write_count = 0;
static int disk_inode_read_count = 0;
static int disk_inode_write_count = 0;
//static int free_blocks = 0;

void report_disk_data_read(){
  disk_data_read_count++;
}

void report_disk_inode_read(){
  disk_inode_read_count++;
}

void report_disk_data_write(){
  disk_data_write_count++;
}

void report_disk_inode_write(){
  disk_inode_write_count++;
}

int get_free_blocks(){
  int b, bi, m, blocks = 0;
  struct buf *bp;
  extern struct superblock sb;

  for(b = 0; b < sb.size; b += BPB){
    bp = bread(ROOTDEV, BBLOCK(b, sb));
    for(bi = 0; bi < BPB && b + bi < sb.size; bi++){
      m = 1 << (bi % 8);
      if((bp->data[bi/8] & m) == 0){
        blocks++;
      }
    }
    brelse(bp);
  }
  return blocks;
}

int report_stats(struct disk_stat *dstat){
  // cprintf("\nDisk data reads: %d", disk_data_read_count);
  // cprintf("\nDisk inode reads: %d", disk_inode_read_count);
  // cprintf("\nDisk data writes: %d", disk_data_write_count);
  // cprintf("\nDisk inode writes: %d", disk_inode_write_count);
  // cprintf("\nNumber of free blocks on disk: %d\n", free_blocks);
  dstat->disk_data_read_count = disk_data_read_count;
  dstat->disk_data_write_count = disk_data_write_count;
  dstat->disk_inode_read_count = disk_inode_read_count;
  dstat->disk_inode_write_count = disk_inode_write_count;
  dstat->free_blocks = get_free_blocks();
  return 0;
}
