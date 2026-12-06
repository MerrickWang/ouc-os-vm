#include "types.h"
#include "riscv.h"
#include "defs.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "proc.h"
#include "pfcount.h"
#include "vm.h"

uint64
sys_exit(void)
{
  int n;
  argint(0, &n);
  kexit(n);
  return 0;  // not reached
}

uint64
sys_getpid(void)
{
  return myproc()->pid;
}

uint64
sys_fork(void)
{
  return kfork();
}

uint64
sys_wait(void)
{
  uint64 p;
  argaddr(0, &p);
  return kwait(p);
}

uint64
sys_sbrk(void)
{
  int n, mode;
  struct proc *p = myproc();
  uint64 addr = p->sz;

  argint(0, &n);
  argint(1, &mode);
  if(mode != SBRK_EAGER && mode != SBRK_LAZY)
    return -1;
  if(n > 0 && (addr >= USYSCALL || (uint64)n > USYSCALL - addr))
    return -1;
  if(n < 0 && (uint64)(-(long)n) > addr)
    return -1;

  if(mode == SBRK_LAZY && n > 0)
    p->sz = addr + n; // reserve virtual space; allocate on first access
  else if(growproc(n) < 0)
    return -1;

  return addr;
}

uint64
sys_pause(void)
{
  int n;
  uint ticks0;

  argint(0, &n);
  if(n < 0)
    n = 0;
  acquire(&tickslock);
  ticks0 = ticks;
  while(ticks - ticks0 < n){
    if(killed(myproc())){
      release(&tickslock);
      return -1;
    }
    sleep(&ticks, &tickslock);
  }
  release(&tickslock);
  return 0;
}

uint64
sys_kill(void)
{
  int pid;

  argint(0, &pid);
  return kkill(pid);
}

// return how many clock tick interrupts have occurred
// since start.
uint64
sys_uptime(void)
{
  uint xticks;

  acquire(&tickslock);
  xticks = ticks;
  release(&tickslock);
  return xticks;
}

// Print the current process's page table.
uint64
sys_vmprint(void)
{
  struct proc *p = myproc();

  printf("current process: pid=%d name=%s\n",
         p->pid, p->name);

  vmprint(p->pagetable);

  return 0;
}

// TODO: print pte\pa pages\offset\PA for the given virtual address.
uint64
sys_vmlookup(void)
{
    uint64 va;
    argaddr(0, &va);
    return vmlookup(myproc()->pagetable, va);
}
uint64
sys_pfcount(void)
{
  int mode;
  argint(0, &mode);

  struct proc *p = myproc();

  switch(mode){
  case PF_READ:
    return p->read_faults;
  case PF_WRITE:
    return p->write_faults;
  case PF_TOTAL:
    return p->read_faults + p->write_faults;
  case PF_RESET:
    p->read_faults = 0;
    p->write_faults = 0;
    return 0;
  default:
    return PF_ERROR;
  }
}
