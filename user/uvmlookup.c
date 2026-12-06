#include "kernel/types.h"
#include "user/user.h"

int
main(int argc, char **argv)
{
  uint64 va = 0;
  if(argc != 2){
    fprintf(2, "usage: uvmlookup <virtual_address>\n");
    exit(1);
  }
  char *s = argv[1];
  if(s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) s += 2;
  if(!*s) goto invalid;
  for(; *s; s++){
    int d;
    if(*s >= '0' && *s <= '9') d = *s - '0';
    else if(*s >= 'a' && *s <= 'f') d = *s - 'a' + 10;
    else if(*s >= 'A' && *s <= 'F') d = *s - 'A' + 10;
    else goto invalid;
    if(va > (~(uint64)0 - d) / 16) goto invalid;
    va = va * 16 + d;
  }
  printf("=== OUC uvmlookup ===\nquery VA     : %p\n", (void *)va);
  exit(vmlookup(va) < 0);
invalid:
  fprintf(2, "invalid hexadecimal address\n");
  exit(1);
}
