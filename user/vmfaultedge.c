#include "kernel/types.h"
#include "kernel/riscv.h"
#include "user/user.h"

static void
fail(const char *label)
{
  fprintf(2, "vmfaultedge: FAIL: %s\n", label);
  exit(1);
}

// The compiler must keep the volatile accesses that trigger page faults.
static void
check_killed(int which, uint64 va, const char *label)
{
  int pid = fork();
  if(pid < 0)
    fail("fork");
  if(pid == 0){
    volatile uchar *address = (volatile uchar *)va;
    if(which == 0){
      uchar value = *address;
      exit(value == 0 ? 0 : 1);
    }
    *address = 0x5a;
    exit(0);
  }
  int status = 0;
  if(wait(&status) != pid || status != -1)
    fail(label);
  printf("%s: PASS\n", label);
}

int
main(void)
{
  uint64 old_end = (uint64)sbrk(0);
  uint64 first_page = PGROUNDUP(old_end);
  uint64 partial_page = first_page + PGSIZE;
  int reserve = (int)(partial_page + 64 - old_end);
  if(sbrklazy(reserve) == SBRK_ERROR)
    fail("sbrklazy");

  // Offset 64 is the break, although its page begins below the break.
  check_killed(0, partial_page + 64, "reject break inside unmapped page");

  volatile uchar *partial = (volatile uchar *)(partial_page + 63);
  if(*partial != 0)
    fail("new partial page was not zeroed");
  *partial = 0xa5;
  if(*partial != 0xa5)
    fail("write after load fault");
  printf("last legal byte and write after read: PASS\n");

  check_killed(1, (uint64)main, "reject write to mapped code");
  printf("VMFAULT EDGE TEST PASSED\n");
  exit(0);
}
