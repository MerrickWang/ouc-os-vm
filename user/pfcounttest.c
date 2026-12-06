#include "kernel/types.h"
#include "kernel/riscv.h"
#include "kernel/pfcount.h"
#include "user/user.h"

static void
check_value(const char *label, uint64 actual, uint64 expected)
{
  if(actual != expected){
    printf("%s: FAIL actual=%lu expected=%lu\n", label, actual, expected);
    exit(1);
  }
}

static void
check_counts(const char *label, uint64 expected_read, uint64 expected_write)
{
  uint64 reads = pfcount(PF_READ);
  uint64 writes = pfcount(PF_WRITE);
  uint64 total = pfcount(PF_TOTAL);
  int ok = reads == expected_read && writes == expected_write &&
           total == expected_read + expected_write;

  printf("%s: read=%lu write=%lu total=%lu %s\n",
         label, reads, writes, total, ok ? "PASS" : "FAIL");
  if(!ok){
    printf("  expected read=%lu write=%lu total=%lu\n",
           expected_read, expected_write, expected_read + expected_write);
    exit(1);
  }
}

int
main(void)
{
  // An extra page leaves room to round up an unaligned heap boundary.
  char *base = sbrklazy(4 * PGSIZE);
  if(base == SBRK_ERROR){
    fprintf(2, "pfcounttest: sbrklazy failed\n");
    exit(1);
  }
  volatile uchar *a = (volatile uchar *)PGROUNDUP((uint64)base);
  volatile uchar *b = a + PGSIZE;
  volatile uchar *c = b + PGSIZE;

  check_counts("reserve only", 0, 0);
  check_value("initial reset", pfcount(PF_RESET), 0);

  check_value("A initial value", *a, 0);
  check_counts("first read A", 1, 0);

  *b = 0xa5;
  check_value("B first write value", *b, 0xa5);
  check_counts("first write B", 1, 1);

  *a = 0x5a;
  check_value("A write value", *a, 0x5a);
  check_counts("write to mapped A", 1, 1);

  check_value("invalid mode", pfcount(-1), PF_ERROR);
  check_counts("after invalid mode", 1, 1);

  check_value("reset", pfcount(PF_RESET), 0);
  check_counts("after reset", 0, 0);
  check_value("retained A value", *a, 0x5a);
  check_value("retained B value", *b, 0xa5);
  check_counts("read mapped A and B after reset", 0, 0);

  *c = 0x33;
  check_value("C write value", *c, 0x33);
  check_counts("first write C after reset", 0, 1);
  printf("PFCOUNT TEST PASSED\n");
  exit(0);
}
