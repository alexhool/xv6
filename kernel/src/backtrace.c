#include "asm/x86.h"
#include "backtrace.h"
#include "stab.h"
#include "stdio.h"
#include "string.h"

void
backtrace()
{
  uint ebp;
  cprintf("Backtrace:\n");
  read_ebp(ebp);
  uint* bp = (uint*) ebp;
  int count = 0;

  while (*bp != 0xF00 && count < 9) {
    uint returnAddr = *(bp + 1);

    struct stab_info info;
    int valid = stab_info(returnAddr, &info);
    if (!valid) {
      int offset = returnAddr - info.eip_fn_addr;

      char name[32];
      strncpy(name, info.eip_fn_name, info.eip_fn_namelen);
      name[info.eip_fn_namelen] = '\0';

      cprintf("   <0x%x> %s+%d\n", returnAddr, name, offset);
    } else {
      cprintf("   <0x%x> <unknown>+0\n", returnAddr);
    }

    bp = (uint*) *bp;
    count++;
  }
}