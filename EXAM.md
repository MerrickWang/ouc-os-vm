## 1. 实验步骤

### 1.1 实验设计思想

延迟分配把虚拟地址空间的预留与物理页的分配分开。访问尚未映射的合法地址可能触发缺页，越界访问和违反页表权限的访问也可能触发缺页。因此，本实验设置三类对照场景，要求结合故障地址和页表状态判断异常能否恢复。

实验将**缺页分类与处理**和**恢复结果统计**分成两个步骤。前者判断是否可以补页，后者只记录成功恢复的读、写缺页。通过比较首次访问、重复访问和非法访问的实测结果，可以核对程序是否在正确的路径完成补页和计数。

### 1.2 阅读缺页处理代码

阅读 `kernel/trap.c` 中的 `usertrap()`。找到读取 `scause` 和 `stval` 的位置，以及调用 `handle_user_page_fault()` 的分支。结合下表确认实验代码中变量和接口的含义。

| 变量或接口 | 含义 |
|---|---|
| `struct proc *p` | 当前进程。`p->pagetable` 是用户页表，`p->sz` 是当前进程地址空间的排他上界。 |
| `uint64 cause` | 异常原因。`13`（`0xd`）表示加载缺页，`15`（`0xf`）表示存储缺页。调用方已筛选这两种异常。 |
| `uint64 va` | 从 `stval` 取得的原始故障虚拟地址，包含页内偏移。 |
| `MAXVA`、`PGROUNDDOWN(va)` | 本工程的虚拟地址排他上界，以及将地址向下对齐到页首的宏。二者定义在 `kernel/riscv.h`。 |
| `ismapped(pagetable, va)` | 查询现有页表。存在有效映射时返回 `1`，否则返回 `0`。查询过程不创建新页表。 |
| `vmfault(pagetable, va, read)` | 尝试补页。参数 `read` 非零表示读，零表示写。成功返回物理页基址，失败返回 `0`。 |
| `p->read_faults`、`p->write_faults` | 当前进程成功恢复的读、写缺页次数，已在创建进程时初始化。 |

两个内存辅助函数的声明在 `kernel/defs.h`，实现位于 `kernel/vm.c`。`p->trapframe->epc` 保存用户态返回时要恢复的指令地址。

### 1.3 实验步骤一 · 分类处理缺页（TODO 1）

补全 `handle_user_page_fault()` 的函数体：

```c
static enum fault_result
handle_user_page_fault(struct proc *p, uint64 cause, uint64 va)
```

用原始故障地址检查地址范围，用页首地址查询该页的映射状态。对合法且尚未映射的地址，应将原始故障地址和对应的访问类型传给 `vmfault()`。所有处理路径都应返回表中已有的枚举常量。

| 故障情况 | 函数应返回 | 错误日志标签 |
|---|---|---|
| 原始故障地址达到或超过 `MAXVA` 或 `p->sz` | `FAULT_OUT_OF_RANGE` | `out-of-range` |
| 地址在范围内，但所在页已有有效映射 | `FAULT_ALREADY_MAPPED` | `already-mapped` |
| 地址合法且尚未映射，但 `vmfault()` 处理失败 | `FAULT_RESOLVE_FAILED` | `resolve-failed` |
| 读缺页成功恢复 | `FAULT_RESOLVED_READ` | 无 |
| 写缺页成功恢复 | `FAULT_RESOLVED_WRITE` | 无 |

TODO 1 返回的是**缺页分类结果**。`vmfault()` 返回的是**物理页基址或失败值**。已有有效映射时，保留原映射及其权限。错误日志和进程终止由调用方处理。

### 1.4 实验步骤二 · 更新恢复计数（TODO 2）

在 `usertrap()` 的 `switch(result)` 内找到 TODO 2，补全**两个成功分支**：

- `FAULT_RESOLVED_READ` 对应更新 `p->read_faults`。
- `FAULT_RESOLVED_WRITE` 对应更新 `p->write_faults`。

每个成功分支只增加对应的计数一次，并结束该分支，避免落入其他分支。三个失败分支已提供，会根据结果打印诊断并标记进程退出。成功补页后，使用原有返回流程恢复用户态执行。

### 1.5 验证

完成两个 TODO 后，在 Ubuntu 终端编译并启动：

```bash
make qemu CPUS=1
```

进入 xv6 Shell 后，依次运行：

```text
pfcounttest
vmfaultedge
vmfaulttest
```

| 测试程序 | 检查内容 |
|---|---|
| `pfcounttest` | 记录延迟申请后、首次读与首次写、重复访问、清零及清零后再次访问的计数变化。检查程序最后是否输出 `PFCOUNT TEST PASSED`。 |
| `vmfaultedge` | 核对访问尚未映射的堆末端、访问堆末端前一字节、写入已映射的只读代码页三种情况。记录日志中的实际分类，检查程序最后是否输出 `VMFAULT EDGE TEST PASSED`。 |
| `vmfaulttest` | 核对原 C2 的单页、多页、跨页和非法访问四项测试。 |

请保留逐项输出。对由测试子进程故意触发的异常，应结合错误标签、子进程退出状态及测试程序的判定分析结果。

---

## 2. 实验问题

### 2.1 问题 1

在 `vmfaultedge` 中，堆末端与末端前一字节位于同一个尚未映射的页。请从本次运行记录中摘录故障地址，并说明为什么必须先检查原始故障地址，再按页对齐。

### 2.2 问题 2

首次写入尚未映射的合法堆页和尝试写入已映射的只读代码页，都可能触发存储缺页。请结合你的代码和实际输出，说明两者如何区分，以及合法补页完成后用户程序应从哪条指令继续执行。
