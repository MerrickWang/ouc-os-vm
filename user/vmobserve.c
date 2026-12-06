#include "kernel/types.h"
#include "user/user.h"

int global_var = 123;

int
main(void)
{
  int local_var = 456;

  printf("\n===OUC===c1: address analysis ===\n");
  // printf("TODO: <vmobserve.c> fix address analysis\n");
  // TODO: c1-1: address analysis:VA\VPN[2]\VPN[1]\VPN[0]\offset
  uint64 stack = (uint64)&local_var;
  printf("stack address : 0x%lx\n", stack);

  // Sv39 手动拆分：VPN 每级 9 位，offset 12 位 右移定位，再用掩码保留目标位
  printf("VPN[2]       : %d\n", (int)((stack >> 30) & 0x1FF));
  printf("VPN[1]       : %d\n", (int)((stack >> 21) & 0x1FF));
  printf("VPN[0]       : %d\n", (int)((stack >> 12) & 0x1FF));
  printf("offset       : 0x%lx\n", stack & 0xFFF);



  printf("\n===OUC===c1: address analysis Done ===\n");

  // calling vmprint() to print the current process's page table
  printf("\n===OUC===c1: vmprint() ===\n");
  if(vmprint() < 0){
    printf("vmprint failed\n");
    exit(1);
  }
  printf("\n===OUC===c1: vmprint() Done ===\n");



  exit(0);
}
