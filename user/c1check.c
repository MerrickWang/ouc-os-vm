#include "kernel/types.h"
#include "kernel/riscv.h"
#include "kernel/memlayout.h"
#include "user/user.h"

int main(int argc, char **argv) {
  if(argc == 2){ exit(ugetpid() != getpid()); }
  for(int i=0; i<80; i++){
    int pid=fork(), status;
    if(pid < 0) exit(1);
    if(pid == 0){
      if(ugetpid() != getpid()) exit(2);
      char *args[]={"c1check", "exec", 0};
      exec(args[0], args);
      exit(3);
    }
    if(wait(&status) != pid || status != 0) exit(4);
  }
  int pid=fork(), status;
  if(pid < 0) exit(5);
  if(pid == 0){ *(volatile int *)USYSCALL = 123; exit(6); }
  if(wait(&status) != pid || status != -1) exit(7);
  if(ugetpid() != getpid()) exit(8);
  printf("C1 lifecycle and read-only tests PASSED\n");
  exit(0);
}
