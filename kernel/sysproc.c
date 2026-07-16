#include "types.h"
#include "riscv.h"
#include "param.h"
#include "defs.h"
#include "date.h"
#include "memlayout.h"
#include "spinlock.h"
#include "proc.h"

uint64
sys_exit(void)
{
  int n;
  if(argint(0, &n) < 0)
    return -1;
  exit(n);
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
  return fork();
}

uint64
sys_wait(void)
{
  uint64 p;
  if(argaddr(0, &p) < 0)
    return -1;
  return wait(p);
}

uint64
sys_sbrk(void)
{
  int addr;
  int n;

  if(argint(0, &n) < 0)
    return -1;
  
  addr = myproc()->sz;
  if(growproc(n) < 0)
    return -1;
  return addr;
}

uint64
sys_sleep(void)
{
  int n;
  uint ticks0;


  if(argint(0, &n) < 0)
    return -1;
  acquire(&tickslock);
  ticks0 = ticks;
  while(ticks - ticks0 < n){
    if(myproc()->killed){
      release(&tickslock);
      return -1;
    }
    sleep(&ticks, &tickslock);
  }
  release(&tickslock);
  return 0;
}


#ifdef LAB_PGTBL
uint64
sys_pgaccess(void)
{
    uint64 base;
    int npages;
    uint64 mask_addr;
    uint64 mask = 0;
    pte_t *pte;
    
    // 获取参数
    if (argaddr(0, &base) < 0)
        return -1;
    if (argint(1, &npages) < 0)
        return -1;
    if (argaddr(2, &mask_addr) < 0)
        return -1;
    
    // 限制检查页数
    if (npages > 64)
        return -1;
    
    struct proc *p = myproc();
    
    // 遍历每一页
    for (int i = 0; i < npages; i++) {
        // 获取当前页的虚拟地址
        uint64 va = base + i * PGSIZE;
        // 通过 walk 获取 PTE
        pte = walk(p->pagetable, va, 0);
        
        if (pte && (*pte & PTE_A)) {
            // 如果访问位被设置，在 mask 中对应位置 1
            mask |= (1L << i);
            // 清除访问位（让下次可以重新检测）
            *pte &= ~PTE_A;
        }
    }
    
    // 复制结果到用户空间
    if (copyout(p->pagetable, mask_addr, (char *)&mask, sizeof(mask)) < 0)
        return -1;
    
    return 0;
}
#endif

uint64
sys_kill(void)
{
  int pid;

  if(argint(0, &pid) < 0)
    return -1;
  return kill(pid);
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

