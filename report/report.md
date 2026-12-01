# 操作系统实验报告

## 实验基本信息

| 项目 | 内容 |
|------|------|
| **实验名称** | Lab5：用户程序 |
| **小组成员** | 2413195-钟沁涵、2413467-徐熙凯、2413533-蔡芷涵 |
| **完成日期** | 2026年12月1日 |

### 小组分工

练习如何分工？

| 成员 | 负责的练习/模块 |
|------|----------------|
| 2413195-钟沁涵| 功能模块一：用户态系统调用功能；必做分支任务：GDB调试系统调用以及返回 |
| 2413467-徐熙凯 | 功能模块三：复制用户进程；Challenge 1：COW、对应测试与报告。 |
| 2413533-蔡芷涵 | 功能模块二：创建并加载第一个用户进程；功能模块四：其余系统调用；Challenge 2；对应测试、报告与全组联调。 |

实验报告如何分工？

成员A：2413195-钟沁涵负责功能模块一的设计与实现、系统调用及异常处理机制分析、双GDB联合调试、TCG指令翻译机制分析，以及对应的实验报告、实验截图和AI提示词记录。

成员B：2413467-徐熙凯负责 fork 复制链路、COW 状态转换与安全边界、测试和提示词记录。

成员C：2413533-蔡芷涵负责首个用户进程的创建、ELF程序装载、用户地址空间建立及相关进程控制系统调用的实现，并完成Challenge 2分析、功能测试、全组集成调试及对应的实验报告和AI提示词记录。

---

## 一、实验目的

本实验的主要目的是：

1. 了解第一个用户进程的创建、装载及执行过程，理解操作系统如何从内核态首次进入用户态。
2. 理解系统调用框架的实现机制，掌握用户程序通过ecall指令进入内核态并通过sret指令返回用户态的完整过程。
3. 了解ucore如何通过sys_fork、sys_exec、sys_exit、sys_wait等系统调用实现用户进程管理。
4. 掌握用户栈与内核栈的切换机制，理解TrapFrame在异常处理与上下文恢复过程中的作用。
5. 使用双GDB联合调试ucore与QEMU，观察系统调用过程中CPU特权级、程序计数器及相关控制状态寄存器的变化。
6. 了解QEMU的TCG动态指令翻译机制，理解模拟器如何实现RISC-V特权指令的执行。
7. 学习通过规范化提示词、源码分析及迭代验证的方式，使用AI辅助完成操作系统核心功能的开发与调试。

---

## 二、实验环境

### 2.1 AI 工具使用情况

| 成员 | AI 编程工具 | 底层模型 | 主要用途 |
|------|------------|----------|----------|
| 2413195-钟沁涵 | ChatGPT | GPT-6 | Spec设计、代码实现、错误分析及双GDB调试 |
| 2413467-徐熙凯 | Codex 桌面应用 | GPT-6.1 | 进程复制、COW机制实现及独立模块测试 |
| 2413533-蔡芷涵 | ChatGPT（网页端） | GPT-6系列 | 代码设计、故障定位及全组集成测试 |

**说明：**

- **AI 编程工具**：指具体使用的终端工具、编辑器插件、桌面应用或浏览器界面。
- **底层模型**：指该工具使用的大语言模型及版本。

### 2.2 实验环境配置

| 环境项目 | 成员A | 成员B | 成员C |
|----------|-------|-------|-------|
| 主机操作系统 | Windows 11 | Windows | Windows |
| Linux实验环境 | WSL2 Ubuntu 26.04.1 LTS | WSL2 Ubuntu | WSL2 Ubuntu 24.04 |
| 开发工具 | VSCode Remote WSL | Codex 桌面应用 | VSCode Remote WSL |
| 目标体系结构 | RISC-V 64位 | RISC-V 64位 | RISC-V 64位 |
| 交叉编译工具链 | riscv64-unknown-elf-gcc | SiFive GCC 10.2.0 | SiFive GCC 10.2.0 |
| 模拟器 | QEMU 10.2.1 | QEMU 4.1.1 | QEMU 4.1.1 |
| 调试工具 | GNU GDB 17.1、gdb-multiarch | — | SiFive GDB 10.1 |
| 版本管理工具 | Git | Git | Git |
| 实验仓库 | OS48Team | OS48Team | OS48Team |
| 实验分支 | lab5 | lab5 | lab5 |

注：表中“—”表示原实验记录未明确说明具体配置。

### 2.3 各成员实验与验证环境说明

**成员A：**

为了完成双GDB联合调试，另外编译了包含完整调试信息的QEMU 10.2.1，使用普通GDB调试QEMU模拟器本身，使用gdb-multiarch调试QEMU中运行的ucore及用户程序。

正式实验目录为 `/home/asus/oslab/OS48Team/code`，独立测试目录为 `/home/asus/oslab/lab5_A_test`。正式实验仓库与独立测试环境相互分离，不将独立测试环境中临时补充的其他模块提交至正式仓库。

**成员B：**

使用QEMU 4.1.1、SiFive GCC 10.2.0及OpenSBI v0.4，在临时副本中完成用户进程复制、COW机制及资源回收相关测试，保留正式工程及原始评分脚本。

**成员C：**

使用WSL2 Ubuntu 24.04及VSCode Remote WSL进行开发。为解决实验环境兼容问题，重新编译安装QEMU 4.1.1，并配置SiFive GCC 10.2.0及GDB 10.1工具链。

正式实验目录为 `/home/czh18/OS48Team-lab5/code`。在完成各成员代码集成后，通过原有自动评分脚本完成全组验证，最终获得130/130分。

---

## 三、实验整体逻辑分析

### 3.1 本章节的逻辑主线

Lab4实现了内核线程的创建、调度与上下文切换，但是程序仍然运行在内核态，尚未实现真正意义上的用户程序执行。

Lab5围绕用户进程管理展开，在已有内存管理、异常处理和内核线程机制的基础上，进一步建立用户态程序的运行环境，并通过系统调用实现用户态与内核态之间的受控交互。

用户程序与内核程序的主要区别在于运行特权级不同。用户程序运行在U态，不能直接执行特权指令或任意访问内核资源。当用户程序需要操作系统提供服务时，必须通过系统调用进入S态，由内核完成相应操作。

本实验的核心逻辑可以概括为：

    创建用户进程
          ↓
    建立用户地址空间
          ↓
    装载用户程序及初始化上下文
          ↓
    进入用户态执行
          ↓
    通过ecall发起系统调用
          ↓
    进入内核态并保存上下文
          ↓
    执行相应的内核服务
          ↓
    恢复上下文并通过sret返回用户态
          ↓
    进程退出及资源回收

通过上述流程，ucore从只能运行内核线程的操作系统，进一步发展为能够装载、运行和管理用户程序的操作系统。

其中，系统调用机制是连接用户程序与操作系统内核的关键，也是本实验其他用户进程管理功能能够正常运行的基础。

### 3.2 功能的逐步实现

本实验按照以下逻辑顺序逐步实现各项功能：

1. 首先实现**用户态系统调用功能**。

   完善系统调用分发机制及异常处理入口，使用户程序能够通过ecall指令进入内核，并在内核完成相应操作后正确返回用户态。同时完善用户栈与内核栈的切换，以及TrapFrame的保存与恢复机制，为其他用户进程管理功能提供统一入口。

2. 接着实现**创建并加载第一个用户进程的功能**。

   在已有内核线程机制的基础上，建立用户进程的地址空间，装载ELF格式的用户程序，初始化用户栈及TrapFrame，并使CPU通过异常返回机制首次进入用户态。

3. 然后实现**复制用户进程的功能**。

   通过fork系统调用创建子进程，完成进程控制块、执行上下文及用户地址空间的复制，使操作系统能够同时管理多个用户进程。

4. 最后实现**其余系统调用功能**。

   完善进程退出、等待、主动让出CPU及终止等功能，实现进程资源回收与父子进程管理，形成完整的用户进程生命周期。

上述功能之间存在明确的逻辑依赖关系。系统调用机制提供统一的服务入口，用户进程创建与装载提供实际运行对象，进程复制扩展多进程运行能力，进程退出和等待则完成资源回收及生命周期管理。

---

## 四、实验内容与实现

### 功能模块一：用户态系统调用功能

**负责人：** 2413195-钟沁涵

#### 模块功能描述

**需要实现/修改的函数：**

```c
// kern/trap/trap.c
void exception_handler(struct trapframe *tf);

// kern/syscall/syscall.c
void syscall(void);

static int sys_exit(uint64_t arg[]);
static int sys_fork(uint64_t arg[]);
static int sys_wait(uint64_t arg[]);
static int sys_exec(uint64_t arg[]);
static int sys_yield(uint64_t arg[]);
static int sys_kill(uint64_t arg[]);
static int sys_getpid(uint64_t arg[]);
static int sys_putc(uint64_t arg[]);
static int sys_pgdir(uint64_t arg[]);
```

此外，本模块还涉及kern/trap/trapentry.S中的以下汇编宏与执行入口：

```asm
SAVE_ALL
RESTORE_ALL
__alltraps
__trapret
```

**功能说明：**

本模块主要负责建立用户程序与内核之间的系统调用通道，使用户程序能够在受限的用户态下，通过统一接口请求操作系统提供服务。

系统调用的完整执行过程主要分为以下几个阶段。

**（1）用户态系统调用参数准备**

用户程序通过user/libs/syscall.c中的系统调用封装函数发起服务请求。

按照本实验规定的参数传递方式，系统调用号保存在a0寄存器中，最多五个系统调用参数分别保存在a1至a5寄存器中。

参数准备完成后，用户程序执行ecall指令，触发环境调用异常。

**（2）异常入口与上下文保存**

用户态执行ecall后，CPU由U态切换至S态，并根据stvec寄存器保存的地址进入内核异常处理入口。

在trapentry.S中，SAVE_ALL宏负责保存通用寄存器及相关控制状态寄存器。

与之前仅运行内核线程的实验不同，Lab5中的用户进程同时拥有用户栈和内核栈。因此，异常进入内核时必须先根据sscratch与sp寄存器的状态完成必要的栈切换，再将上下文保存到内核栈中的TrapFrame结构。

TrapFrame中保存的信息主要包括：

- 通用寄存器的内容；
- 异常发生时的程序计数器；
- CPU状态寄存器；
- 异常原因；
- 异常相关地址信息。

**（3）系统调用异常识别**

在kern/trap/trap.c中，exception_handler()根据异常原因识别用户态环境调用异常。

对于CAUSE_USER_ECALL，需要将TrapFrame中保存的异常返回地址增加4字节，再调用内核系统调用分发函数。

核心处理逻辑如下：

```c
case CAUSE_USER_ECALL:
    tf->epc += 4;
    syscall();
    break;
```

由于ecall指令长度为4字节，增加异常返回地址可以保证系统调用结束后执行下一条用户指令，避免重复执行同一条ecall指令。

**（4）系统调用分发**

在kern/syscall/syscall.c中，syscall()首先获取当前进程保存的TrapFrame，并从a0寄存器对应字段中读取系统调用号。

```c
struct trapframe *tf = current->tf;
uintptr_t num = tf->gpr.a0;
```

随后判断系统调用号是否处于合法范围，以及对应的系统调用处理函数是否存在。

```c
if (num < NUM_SYSCALLS && syscalls[num] != NULL)
```

当系统调用号合法时，从TrapFrame中提取参数，调用系统调用表中对应的内核处理函数，并将返回值写回TrapFrame中a0寄存器对应的字段。

通过系统调用表，可以将用户程序的服务请求统一分发至不同的内核功能模块。

例如：

| 系统调用 | 对应服务 |
|----------|----------|
| SYS_exit | 退出当前进程 |
| SYS_fork | 创建子进程 |
| SYS_wait | 等待子进程退出 |
| SYS_exec | 装载并执行新的程序 |
| SYS_yield | 主动让出CPU |
| SYS_kill | 请求终止指定进程 |
| SYS_getpid | 获取当前进程编号 |
| SYS_putc | 输出字符 |
| SYS_pgdir | 输出页表相关信息 |

系统调用模块负责参数传递与服务分发，而进程创建、地址空间复制和资源回收等具体操作由相应的内核模块负责完成。

**（5）恢复上下文并返回用户态**

系统调用处理完成后，程序进入__trapret，使用RESTORE_ALL宏恢复TrapFrame中保存的寄存器。

根据sstatus寄存器中的SPP位判断异常返回的目标特权级，并完成sscratch及栈指针的恢复。

最后执行sret指令，使CPU恢复到相应的特权级，并从sepc指定的地址继续执行。

至此，一次完整的系统调用执行过程结束。

#### 最终提示词

以下提示词根据实际开发过程中的功能规格、接口约束及调试结果进行规范化整理，用于说明本模块最终采用的设计要求，不作为原始对话的逐字记录。

````markdown

**Spec设计：**

[RELY]

1. 实验使用RISC-V 64位体系结构及ucore Lab5框架。
2. 用户态系统调用接口位于user/libs/syscall.c。
3. 系统调用号定义位于libs/unistd.h。
4. 内核系统调用实现位于kern/syscall/syscall.c。
5. 异常处理函数位于kern/trap/trap.c。
6. 上下文保存与恢复汇编代码位于kern/trap/trapentry.S。
7. 当前进程通过current访问，其异常上下文通过current->tf获取。
8. 系统调用号由a0寄存器传递，系统调用参数由a1至a5寄存器传递。
9. 进程管理模块提供do_fork、do_execve、do_exit、do_wait、do_yield和do_kill等接口。
10. 必须遵循已有的数据结构、函数签名、宏定义及RISC-V寄存器使用约定。

[SPECIFICATION]

1. 实现系统调用分发函数syscall()，从当前进程的TrapFrame中获取系统调用号及参数。
2. 对系统调用号进行合法性判断，防止访问系统调用表的非法位置或调用不存在的函数。
3. 根据系统调用号调用相应的内核服务函数，并将返回值写回TrapFrame的a0字段。
4. 完善用户态ecall异常的处理逻辑，在调用syscall()之前将异常返回地址增加4字节。
5. 完善trapentry.S中的上下文保存与恢复逻辑，保证通用寄存器、控制状态寄存器及栈指针得到正确处理。
6. 根据sscratch及sstatus.SPP区分用户态异常与内核态异常，正确完成用户栈与内核栈的切换。
7. 保证异常处理结束后能够通过sret返回用户态，并继续执行ecall之后的指令。
8. 对已有代码进行最小范围修改，不改变其他成员负责的功能模块。
9. 在本人负责的YOUR CODE标记位置填写学号2413195。
10. 严禁修改正式实验仓库中的Makefile及官方评分脚本。

**最终提示词：**

请根据以上Spec及Lab5已有代码框架，分析用户态系统调用的完整实现流程，明确syscall.c、trap.c与trapentry.S之间的接口关系。

首先说明用户程序如何通过a0至a5寄存器传递系统调用号及参数，以及ecall触发异常后如何利用TrapFrame保存这些信息。

随后按照现有函数签名及数据结构设计系统调用分发、异常处理、用户栈和内核栈切换的实现方案。

重点检查系统调用号的边界条件、异常返回地址的更新、寄存器保存与恢复顺序，以及sret返回用户态所需的状态配置。

仅修改成员A负责的三个源代码文件，保留其他成员负责的模块接口，不修改Makefile和评分脚本。

在实现完成后，给出独立编译检查和双GDB调试验证方案，并说明如何通过寄存器变化、函数断点及实际运行结果判断实现是否正确。

````

#### 实现迭代过程

本模块的开发及验证过程主要整理为三个阶段，分别为系统调用代码实现、独立测试环境搭建及双GDB联合调试。

---

##### 第一次迭代

**遇到的问题：**

- Lab5在已有内核线程机制的基础上增加了用户进程，原有异常处理逻辑需要进一步区分用户态和内核态。
- 系统调用号、调用参数及返回值需要通过统一的TrapFrame结构进行传递。
- 用户态系统调用处理完成后，如果没有正确更新异常返回地址，可能导致同一条ecall指令被重复执行。
- 本模块依赖进程管理模块提供的接口，需要在其他成员尚未完成全部功能时保证接口设计正确。

**问题解决策略：**

- 在提示词中明确已有的寄存器传递约定、TrapFrame数据结构及系统调用号定义。
- 将系统调用分发与具体进程管理功能分离，通过已有内核接口完成调用。
- 明确用户态ecall异常的处理要求，在进入系统调用分发函数前更新异常返回地址。
- 结合SAVE_ALL和RESTORE_ALL分析用户栈与内核栈切换过程，保证上下文保存和恢复逻辑一致。
- 限定修改范围，仅完成成员A负责的系统调用及异常处理文件。

**最终结果：**

- 完成kern/syscall/syscall.c的系统调用分发功能。
- 完成kern/trap/trap.c中的相关异常处理逻辑。
- 完成kern/trap/trapentry.S中的上下文保存及恢复逻辑。
- 本人负责的三个源代码文件均通过单独编译检查。
- 在相关代码注释中添加学号2413195。
- 成功提交至GitHub的lab5分支。

对应的Git提交记录为：

```text
5772630 Lab5: implement syscall and trap handling by 2413195
```

本次提交共涉及三个源代码文件，新增220行，删除40行。

**关键改进点总结：**

1. 明确了系统调用号和参数的寄存器传递方式。
2. 完善了系统调用表的合法性判断。
3. 明确了ecall异常返回地址增加4字节的必要性。
4. 将系统调用接口与其他进程管理模块的具体实现分离。

---

##### 第二次迭代

**遇到的问题：**

成员A完成代码实现后，由于其他成员负责的进程管理和内存管理功能尚未全部集成，直接编译整个Lab5工程时出现了基础函数缺失及链接错误。

主要问题包括：

- 物理内存管理模块中的free_list和nr_free尚未完整定义。
- 部分内存管理宏及函数接口与上一实验存在差异。
- proc_init、do_fork、do_exit、do_wait等进程管理函数缺失，导致内核无法完成链接。
- 临时补充的用户程序装载代码使用fence.i指令时，遇到指令集扩展兼容性问题。
- QEMU启动后未正确进入内核。
- 开启Sv39分页机制后发生指令取页异常。
- 非叶页表项设置了PTE_U等保留位，导致实际地址转换失败。

**问题解决策略：**

为了使成员A能够独立完成必做的双GDB调试任务，在正式仓库之外建立独立测试目录lab5_A_test。

在独立测试目录中，参考Lab2至Lab4已经实现的代码，临时补充用户进程运行所需的基础功能。

针对具体问题采取以下措施：

1. 参考已有实验中的物理内存管理与进程调度实现，补充独立测试环境所需的基础函数。
2. 根据Lab5的函数签名调整迁移代码，处理新旧实验之间的接口差异。
3. 通过局部汇编指令集配置解决fence.i的兼容性问题，不修改Makefile。
4. 使用GDB检查内核物理入口、satp、scause、sepc和stval等寄存器，定位分页开启后的指令取页异常。
5. 检查启动页表的第2项与第511项，确认启动过程缺少低地址恒等映射，并在独立测试环境中补充该映射。
6. 阅读QEMU的Sv39页表遍历源码，确认非叶页表项中的D、A、U等位属于保留位。
7. 参考Lab4中已经验证的非叶页表项构造方式，修复独立测试环境中的页表兼容性问题。

其中，为使独立测试环境中的页表自检与修复后的非叶页表项规范一致，临时采用了Lab4中对应的断言条件。该调整未提交至正式实验仓库，也不作为官方评分通过的依据。

**最终结果：**

独立测试环境成功完成完整编译及链接，并生成bin/kernel和bin/ucore.img。

内核运行后通过了以下自检：

```text
check_alloc_page() succeeded!
check_pgdir() succeeded!
check_boot_pgdir() succeeded!
kmalloc_init() succeeded!
check_vma_struct() succeeded!
check_vmm() succeeded.
```

成功装载exit用户程序，并观察到父子进程创建、等待及退出过程。

独立运行测试中出现了exit pass.等成功信息，说明该环境能够支持后续系统调用调试。

正式实验仓库中的Makefile及官方评分脚本保持不变，独立测试环境中的临时模块未上传至GitHub。

**关键改进点总结：**

1. 将个人功能验证与全组代码集成分离，降低了成员之间的开发依赖。
2. 通过GDB寄存器信息定位内核启动问题，而不是仅根据运行输出猜测原因。
3. 结合RISC-V页表规范及QEMU源码分析页表访问异常。
4. 明确正式提交代码与临时测试代码之间的边界，避免覆盖其他成员的实现。

---

##### 第三次迭代

**遇到的问题：**

在进行双GDB联合调试时，主要遇到了以下问题：

- 系统安装的QEMU缺少完整源码级调试信息，无法直接查看内部函数的具体实现。
- 普通GDB与gdb-multiarch分别调试宿主机程序和客户机程序，需要正确协调两个调试器的运行状态。
- 使用Ctrl+C中断QEMU时，出现模拟器意外退出的情况。
- 仅使用异常编号8作为条件断点时，提前捕获了内核态ecall。
- 使用finish观察helper_sret()执行结果时，未能准确停在特权级更新完成的位置。

**问题解决策略：**

- 重新编译带有完整调试信息的QEMU 10.2.1。
- 使用普通GDB调试QEMU源码，使用gdb-multiarch通过1234端口连接并调试ucore。
- 通过add-symbol-file加载用户程序的调试符号，使GDB能够识别用户态函数及汇编指令。
- 在QEMU异常处理断点中同时限制异常编号和CPU当前特权级：

```gdb
break riscv_cpu_do_interrupt if cs->exception_index == 8 && ((RISCVCPU *)cs)->env.priv == 0
```

- 在helper_sret()内部真正更新特权级的源代码位置设置断点，使用next精确观察CPU特权级变化。
- 阅读QEMU的指令翻译及异常处理源码，分析异常编号、寄存器变化与系统调用执行结果之间的关系。

**最终结果：**

本次调试成功验证了以下内容：

- 用户态ecall指令的执行位置及系统调用参数。
- QEMU对用户态环境调用异常的识别。
- CPU从U态切换至S态的过程。
- TrapFrame中系统调用参数的保存。
- 内核syscall()函数的正确分发。
- 异常返回地址从0x800106更新为0x80010a。
- helper_sret()恢复特权级的过程。
- CPU从S态切换至U态。
- 用户程序返回后继续执行。
- ecall与sret指令在QEMU中的TCG翻译机制。

**关键改进点总结：**

1. 在提示词中增加具体QEMU版本、源码位置及调试环境约束。
2. 使用更精确的条件断点区分不同特权级产生的环境调用异常。
3. 使用函数内部源码断点替代不够精确的函数返回断点。
4. 通过实际寄存器数据和函数调用栈验证实现，而不是仅依赖AI生成的代码解释。

---


### 功能模块二：创建并加载第一个用户进程功能

**负责人：** 2413533-蔡芷涵

#### 模块功能描述

**需要实现/修改的函数：**

- `proc_init()`：初始化进程管理结构并创建初始内核进程。
- `init_main()`：创建用户程序启动线程，等待并回收子进程。
- `user_main()`：选择需要执行的用户程序。
- `kernel_execve()`：准备执行用户程序所需的TrapFrame。
- `do_execve()`：完成进程映像替换。
- `load_icode()`：解析ELF文件、建立用户地址空间并初始化用户态执行环境。

其中，`alloc_proc()`和`kernel_thread()`作为成员B此前实现的公共依赖保留原有代码。

**功能说明：**

本模块在Lab4内核线程管理的基础上，建立用户进程独立的虚拟地址空间，使操作系统具备装载并执行用户程序的能力。

第一个用户进程的创建过程如下：

```text
proc_init()
    → 创建idleproc和initproc
    → init_main()
    → kernel_thread(user_main)
    → user_main()
    → kernel_execve()
    → do_execve()
    → load_icode()
    → forkrets()
    → sret
    → 用户态程序运行
```

`proc_init()`首先初始化进程链表和哈希表，创建PID为0的idleproc，并通过kernel_thread()创建PID为1的initproc。随后由init_main()创建执行user_main()的内核线程。

`user_main()`根据编译配置选择嵌入内核镜像的用户程序，默认执行exit测试，也可以通过Makefile指定其他测试程序。

`do_execve()`负责验证程序名称及ELF映像来源。当当前进程已经具有用户地址空间时，先将程序映像保存到临时内核内存，避免释放旧地址空间后无法继续读取程序内容。随后释放旧的mm，调用load_icode()建立新的进程映像。

`load_icode()`是本模块的核心函数，主要完成以下工作：

1. 检查ELF文件头、程序头表和可加载段的合法性。
2. 创建mm_struct及独立的根页表。
3. 根据ELF程序段的读、写、执行权限建立VMA及对应页表映射。
4. 分配物理页，将文件中的有效数据复制到对应虚拟地址，并利用清零操作完成BSS初始化。
5. 建立用户栈，并保留最低端的未映射保护页。
6. 更新当前进程的页表地址，写入satp并刷新TLB。
7. 初始化TrapFrame，设置用户栈指针、ELF入口地址及sstatus相关状态位。

通过清除sstatus中的SPP位，使后续sret返回到U模式，从而完成从内核线程到用户程序的转换。

对于装载过程中发生的内存分配失败或非法ELF情况，统一清理已经建立的页面映射、页表及mm_struct，避免残留不完整的地址空间。

#### 最终提示词

以下提示词根据本次实际开发过程及最终代码采用的接口约束进行规范化整理。

```text
[PROMPT]
根据Lab5实验指导书和成员C的分工，在kern/process/proc.c中
实现首个用户进程的创建、ELF装载及用户态启动功能。
保留成员A、B已经实现的系统调用、进程复制与COW功能。

[RELY]
使用现有proc_struct、mm_struct、vma_struct、trapframe、
ELF文件头以及alloc_proc、kernel_thread、mm_create、
setup_pgdir、mm_map、pgdir_alloc_page、schedule等接口。
复用当前实验的Sv39页表管理和TrapFrame恢复机制。

[GUARANTEE]
保留proc_init、init_main、user_main、kernel_execve、
do_execve和load_icode的现有函数接口。
正确建立用户地址空间、初始化程序段和用户栈。
装载失败时能够释放已经分配的资源。

[SPECIFICATION]
检查ELF文件边界、段大小和用户虚拟地址范围。
根据ELF权限建立VMA和页表映射。
正确复制程序数据并清零BSS。
初始化用户栈指针、程序入口地址和sstatus状态位。
切换页表时正确刷新TLB。
保留Lab5注释，在本人负责的位置标注学号2413533。
不修改评分脚本或其他成员的核心实现。
使用hello和testbss等实际运行结果验证装载功能。
```

#### 实现迭代过程

1. 阅读实验指导书及小组已有代码，确认用户程序装载、进程复制和系统调用之间的依赖关系。在保留成员A、B实现的基础上补充本模块代码。
2. 实现ELF合法性检查、程序段映射、数据复制、BSS清零、用户栈建立及TrapFrame初始化。
3. 编译过程中发现原有工具链无法识别fence.i指令，提示需要Zifencei扩展。为保持指令同步语义，通过其对应机器指令编码实现兼容处理。
4. 更换与实验指导书匹配的QEMU 4.1.1和SiFive GCC 10.2.0工具链后，重新构建并运行用户程序。
5. hello测试成功输出Hello world并正常退出，testbss测试确认BSS初始化结果正确，两个程序退出后的内存回收检查均通过。

---

### 功能模块三：复制用户进程功能

**负责人：** 2413467-徐熙凯

#### 模块功能描述

```c
int do_fork(uint32_t clone_flags, uintptr_t stack, struct trapframe *tf);
static int copy_mm(uint32_t clone_flags, struct proc_struct *proc);
int dup_mmap(struct mm_struct *to, struct mm_struct *from);
int copy_range(pde_t *to, pde_t *from, uintptr_t start, uintptr_t end, bool share);
```

`do_fork()` 分配 PCB 和独立内核栈，设置父进程，经 `copy_mm()`、`copy_thread()` 准备地址空间及现场，再在本地中断保护下分配 PID、加入哈希表、通过 `set_links()` 建立父子和兄弟关系并唤醒。父进程通过返回值获得子进程 PID，子进程 trapframe 的 `a0` 为零。`copy_thread()` 保留用户栈参数，零参数的内核线程使用内核栈顶，适配 A 已实现的从 trapframe 恢复 `sp` 的汇编。

`copy_mm()` 对 `current->mm == NULL` 的内核线程保持空用户地址空间。`CLONE_VM` 增加原 mm 的共享计数。普通 fork 分配新 mm 和根页表，复制 VMA 与用户页映射，成功后设置 mm 引用计数和页表物理地址。失败时依次清理目标映射、中间页表、根页表、VMA/mm，再由调用者释放内核栈与 PCB。`mm_count` 统计共享同一地址空间的进程，物理页引用计数统计页面映射，两者分别维护。

`dup_mmap()` 按原有顺序复制 VMA 的区间和权限。默认调用 `copy_range(..., true)` 建立 COW；定义 `UCORE_FORK_EAGER` 时采用逐页实际复制。`copy_range(..., false)` 分配新页、复制完整 4 KiB 内容并映射，处理源页已经是 COW 的情况，恢复其逻辑写权限。空洞页跳过，分配或映射失败向上返回错误，由 mm 所有者清理目标。

为接入本模块，迁移了小组 Lab4 的 Best Fit、page_init、页映射、启动恒等映射、调度与 switch_to，以及 alloc_proc/kernel_thread 公共依赖。保留 Lab5 新增的进程关系和 A 的用户态 Trap 框架。Sv39 中间表项采用 ptd_create；现有页表测试中的相关断言同步检查中间表项 U 位为零。

#### 最终提示词

```text
[PROMPT]
根据指导书及分工实现成员 B 的用户进程复制和 COW，检查 A 的提交，
完成测试及本人报告后上传 lab5 分支。
[RELY]
现有 PCB、VMA/mm、trapframe、页表接口、引用计数、用户态 Trap 框架，
以及小组 Lab2/4 已验证的资源分配和线程创建代码。
[GUARANTEE]
父进程返回 PID，子进程返回零；线程拥有独立内核栈。
普通 fork 保持写入隔离，CLONE_VM 明确共享 mm。
创建失败可回收部分资源；COW 真正发生写入时才分配数据页。
[SPECIFICATION]
set_links 维护进程树；copy_mm 负责部分目标地址空间清理。
保留 eager 复制路径，默认 COW，使用软件页表位识别 COW。
只对有写权限的 VMA 和带 COW 标记的用户映射处理写保护异常。
检查引用计数、TLB、只读页、重复 fork、内核写用户缓冲区与内存不足。
验证结果记录具体测试条件，原有 A/C 报告保留。
```

#### 实现迭代过程

1. 从 `lab5` 提交 `d1708c6` 克隆独立目录。A 已提交 ecall 分发、sys_* 和用户/内核栈切换，报告含双 GDB 记录。源码检查发现普通工程仍缺少 C 的 proc_init、装载、退出与等待等实现，以及 A 的 sys_pgdir 所需的 print_pgdir 实现。A 的完整双 GDB 步骤本轮未重新执行。
2. 实现复制流程和 COW。首次编译发现 Lab5 trapframe 字段已改名为 `tval`，迁移分配器的 `free_area` 需符合当前头文件 extern 声明；逐一修正字段、链接属性及函数返回类型后，B 相关文件通过编译。完整工程在其他模块缺失处链接失败。
3. QEMU 测试先验证实际页复制、COW 共享、写保护异常重试、内核 copy_to_user、只读保护与资源释放。随后加入分配失败注入，发现原 exit_range 在下一级页表未建立时没有回收空中间目录，空闲页减少 1。改为遍历目标范围的空叶表并检查完整中间表是否为空后回收。四个失败阶段复测，空闲页均恢复原值，进程树与计数保持原值。

#### 与其他模块的接口

A 的异常处理新增 store-page-fault 分支，使用 `tf->tval` 修复 COW 并重试原 store，`epc` 保持原值。C 的 do_wait 写退出码时应复用 copy_to_user，或保持用户虚拟地址写入以触发 COW，避免通过未经检查的物理页直映射写共享页。C 实现 exit/exec 时应按 mm_count 和 page_ref 分别回收地址空间与映射，保留各自的计数语义。

---


### 功能模块四：其余系统调用功能

**负责人：** 2413533-蔡芷涵

#### 模块功能描述

**需要实现/修改的函数：**

```c
int do_exit(int error_code);
int do_wait(int pid, int *code_store);
int do_yield(void);
int do_kill(int pid);
```

**功能说明：**

本模块负责用户进程退出、父进程等待、主动让出CPU以及进程终止请求的处理，使用户进程的生命周期形成完整闭环。

（1）`do_exit()`

首先检查当前进程是否为idleproc或initproc，禁止这两个特殊进程退出。随后调用release_current_mm()切换回内核页表，并在地址空间引用计数归零时释放用户页面、页表和mm_struct。

在本地中断保护下，将当前进程设置为PROC_ZOMBIE，保存退出码。如果父进程正处于WT_CHILD等待状态，则唤醒父进程。对于当前进程尚未退出的子进程，将其重新交由initproc管理。

退出进程最后调用schedule()让出CPU，不再继续执行。

（2）`do_wait()`

父进程通过do_wait()等待指定子进程或任意子进程退出。如果目标子进程已经进入僵尸态，则保存其退出码，将其从进程哈希表和进程关系链表中移除，并释放内核栈及进程控制块。

由于本实验已经支持COW机制，向用户地址空间写入退出码时使用copy_to_user()，防止直接写入共享物理页而破坏父子进程之间的内存隔离。

如果存在目标子进程但其尚未退出，父进程进入PROC_SLEEPING状态并设置WT_CHILD等待标志，由调度器切换到其他进程。被唤醒后重新检查子进程状态。

（3）`do_yield()`

通过将current->need_resched设置为1，通知调度器当前进程主动让出CPU。进程仍保持可运行状态，在后续获得调度机会时可以继续执行。

（4）`do_kill()`

根据PID查找目标进程，检查目标是否合法，并设置PF_EXITING标志。如果目标正处于可中断的睡眠状态，则调用wakeup_proc()将其唤醒，使其能够在适当时机进入退出流程。

do_exit()与do_wait()共同完成分阶段资源回收：进程退出时先释放用户地址空间、保留退出状态；父进程等待时再释放剩余的内核栈和进程控制块。

#### 最终提示词

以下提示词根据实际开发过程及最终实现进行规范化整理。

```text
[PROMPT]
在kern/process/proc.c中实现成员C负责的进程退出、
等待、主动让出CPU及终止请求处理功能。

[RELY]
使用current、proc_struct、mm_struct、schedule、
wakeup_proc、exit_mmap、put_pgdir、mm_destroy、
unhash_proc、remove_links、copy_to_user及现有进程状态标志。

[GUARANTEE]
保留do_exit、do_wait、do_yield、do_kill的函数签名。
退出进程能够正确回收资源，父进程能够正常等待和获取退出码。
被终止的等待进程可以被唤醒，主动让出CPU后仍可继续运行。

[SPECIFICATION]
禁止idleproc和initproc退出。
按照mm引用计数释放用户地址空间。
维护僵尸进程状态、退出码及父子进程关系。
由initproc接管孤儿进程。
检查等待参数及退出码写入地址的合法性。
使用COW安全的copy_to_user接口。
在适当的临界区内完成进程状态与关系链表的修改。
通过exit、yield、waitkill和forktest等程序验证功能，
保留实验标注，不修改评分标准。
```

#### 实现迭代过程

1. 完成进程退出、等待、让出CPU及终止请求处理逻辑，并与已有进程复制、调度和系统调用模块进行联调。
2. exit、yield和spin等测试通过，说明进程控制的基本功能能够正常运行。
3. 在forktest测试中，32个子进程均正常执行和退出，但最终空闲物理页数量由31558减少至31555。
4. 为定位原因，临时增加SLOB空闲页统计功能。运行结果表明，SLOB内部完整空闲页数量由1增加至4，变化量恰好与物理内存空闲页减少的数量一致。
5. 在公共内存管理模块kmalloc.c中增加slob_reclaim_pages()，将完全空闲的物理页从SLOB空闲链表中移除并归还物理内存管理器，同时保留不完整的空闲块。
6. 重新运行forktest，内存回收检查通过。进一步执行waitkill和cowtest，验证进程等待、终止及COW功能在集成环境中正常运行。删除临时诊断代码后重新执行完整自动评分，最终获得130/130分。

---

### 练习：GDB调试系统调用以及返回（必做分支任务）

**负责人：** 2413195-钟沁涵

本分支任务使用双GDB联合调试的方法，观察用户程序通过ecall进入内核以及通过sret返回用户态的完整执行过程，并结合QEMU源码分析RISC-V特权指令的模拟执行及TCG动态指令翻译机制。

#### 1. 双GDB调试环境搭建

普通GDB负责调试QEMU模拟器本身，观察QEMU内部的异常处理函数、特权级切换函数及相关CPU状态结构。

gdb-multiarch负责调试QEMU中运行的RISC-V操作系统及用户程序，观察系统调用指令、寄存器、TrapFrame及内核函数的执行情况。

在第一个终端中启动带调试信息的QEMU：

```bash
cd ~/oslab/lab5_A_test

gdb -q --args \
    ~/oslab/qemu-10.2.1/build-debug/qemu-system-riscv64 \
    -machine virt \
    -m 128M \
    -nographic \
    -bios default \
    -kernel bin/ucore.img \
    -s -S
```

其中，-s用于开启GDB远程调试端口，-S用于在模拟CPU启动时暂停执行。

在普通GDB中执行：

```gdb
set pagination off
run
```

在第二个终端启动支持RISC-V体系结构的GDB：

```bash
cd ~/oslab/lab5_A_test
gdb-multiarch -q bin/kernel
```

连接QEMU远程调试端口：

```gdb
set pagination off
set architecture riscv:rv64
target remote localhost:1234
```

由于内核ELF文件中没有直接提供用户程序的完整调试符号，因此需要额外加载exit用户程序的符号表：

```gdb
add-symbol-file obj/__user_exit.out
```

加载完成后，可以直接观察用户程序的函数名称及相关汇编指令。

#### 2. 定位用户态ecall指令

在用户态系统调用函数附近设置断点，通过反汇编及单步执行找到ecall指令。

主要使用的GDB指令如下：

```gdb
break user/libs/syscall.c:18
continue
display/i $pc
si
```

经过单步执行，观察到系统调用封装函数依次将系统调用号与参数加载至a0至a5寄存器，最终停在ecall指令之前。

本次实验中ecall指令地址为：

```text
0x800106
```

在后续调试中可以直接设置地址断点：

```gdb
break *0x800106
```

通过以下指令查看系统调用参数：

```gdb
info registers pc sp a0 a1 a2 a3 a4 a5
info registers sstatus sepc scause stvec sscratch
x/5i $pc
```

观察结果如下：

| 寄存器 | 实际值 | 说明 |
|--------|--------|------|
| pc | 0x800106 | 即将执行ecall指令 |
| sp | 0x7ffffe50 | 用户栈指针 |
| a0 | 30 | SYS_putc系统调用号 |
| a1 | 73 | 待输出字符I的ASCII编码 |
| stvec | 0xffffffffc0200cdc | 内核异常处理入口 |
| sscratch | 0xffffffffc049d000 | 保存的内核栈指针 |

由此可以判断，本次系统调用是用户程序请求内核输出字符I。

a2至a5中虽然也存在寄存器数值，但SYS_putc只需要一个有效参数，因此其余参数不参与本次字符输出操作。

#### 3. QEMU对ecall指令的处理

在普通GDB中对QEMU内部异常处理函数设置条件断点：

```gdb
break riscv_cpu_do_interrupt if cs->exception_index == 8 && ((RISCVCPU *)cs)->env.priv == 0
```

在gdb-multiarch中执行ecall指令：

```gdb
si
```

普通GDB成功进入以下函数：

```c
void riscv_cpu_do_interrupt(CPUState *cs);
```

该函数位于：

```text
target/riscv/cpu_helper.c
```

通过读取QEMU内部模拟CPU的状态结构，获得以下结果：

```text
cs->exception_index = 0x8
env->pc             = 0x800106
env->priv           = 0
env->mstatus        = 0xa000460a2
env->stvec          = 0xffffffffc0200cdc
```

其中，env是QEMU用于描述RISC-V CPU执行状态的数据结构指针。

env->priv等于0，表示当前模拟CPU处于U态；异常编号为8，表示用户态环境调用异常。

执行riscv_cpu_do_interrupt()后，观察到：

```text
env->priv    = 1
env->pc      = 0xffffffffc0200cdc
env->sepc    = 0x800106
env->scause  = 0x8
env->mstatus = 0xa000460a0
```

可以看到，QEMU完成了以下操作：

1. 将CPU特权级由U态切换至S态。
2. 将发生异常的指令地址保存至sepc。
3. 将异常原因记录至scause。
4. 更新状态寄存器中的相关状态位。
5. 将PC设置为stvec所指向的内核异常处理入口。

该过程模拟了真实RISC-V硬件对用户态环境调用异常的处理行为。

#### 4. 内核系统调用分发与TrapFrame分析

进入内核异常处理流程后，trapentry.S负责保存寄存器上下文，随后调用trap()及相关异常处理函数。

在gdb-multiarch中设置断点：

```gdb
break exception_handler if tf->cause == 8
continue
```

观察TrapFrame中的信息：

```gdb
p/x tf->epc
p/x tf->cause
p tf->gpr.a0
p tf->gpr.a1
p/x tf->status
```

在本次补充调试所观察的后续系统调用中，得到：

```text
tf->epc    = 0x800106
tf->cause  = 0x8
tf->gpr.a0 = 30
tf->gpr.a1 = 32
```

其中，a1等于32，对应ASCII空格字符。由于此次观察的是后续字符输出请求，因此其参数与前一次输出字符I的系统调用不同。

继续在内核系统调用函数中设置断点：

```gdb
break kern/syscall/syscall.c:syscall
continue
```

使用bt观察函数调用关系：

```text
syscall()
    ↑
trap_dispatch()
    ↑
trap()
    ↑
__alltraps()
```

继续检查当前进程及系统调用参数：

```gdb
p current->pid
p current->tf->gpr.a0
p current->tf->gpr.a1
p/x current->tf->epc
```

实际观察结果为：

```text
current->pid        = 2
current->tf->gpr.a0 = 30
current->tf->gpr.a1 = 32
current->tf->epc    = 0x80010a
```

该结果表明：

- 当前执行系统调用的用户进程PID为2。
- 用户程序传递的系统调用号与参数已经正确保存至TrapFrame。
- 内核syscall()函数可以通过当前进程的TrapFrame获取对应参数。
- 异常返回地址已经由0x800106更新至0x80010a。

因此验证了本模块实现的异常处理及系统调用参数传递功能。

#### 5. QEMU对sret指令的处理

系统调用处理结束后，ucore通过RESTORE_ALL恢复寄存器上下文，并执行sret指令。

在普通GDB中设置断点：

```gdb
break helper_sret if env->sepc == 0x80010a
```

成功进入QEMU中的helper_sret()函数。

该函数位于：

```text
target/riscv/op_helper.c
```

执行sret前的状态如下：

| 变量 | 实际值 |
|------|--------|
| env->priv | 1 |
| env->sepc | 0x80010a |
| env->pc | 0xffffffffc0200da2 |
| env->mstatus | 0xa000460a0 |
| env->gpr[10] | 0 |

其中，env->gpr[10]对应RISC-V的a0寄存器，保存本次系统调用的返回值。

通过阅读helper_sret()源码，可以将其核心逻辑概括为：

```c
target_ulong retpc = env->sepc & get_xepc_mask(env);

mstatus = env->mstatus;
prev_priv = get_field(mstatus, MSTATUS_SPP);

mstatus = set_field(mstatus, MSTATUS_SIE,
                    get_field(mstatus, MSTATUS_SPIE));

mstatus = set_field(mstatus, MSTATUS_SPIE, 1);
mstatus = set_field(mstatus, MSTATUS_SPP, PRV_U);

env->mstatus = mstatus;
```

随后执行：

```c
riscv_cpu_set_mode(env, prev_priv, prev_virt);
```

最终返回：

```c
return retpc;
```

上述代码完成了异常返回地址获取、目标特权级确定、中断状态恢复及CPU特权级切换。

为了准确观察特权级变化，在QEMU源码第352行设置断点：

```gdb
break op_helper.c:352 if env->sepc == 0x80010a && env->priv == 1
```

在执行riscv_cpu_set_mode()之前和之后分别读取相关变量。

实际结果如下：

| 观察变量 | 切换前 | 切换后 |
|----------|--------|--------|
| env->priv | 1 | 0 |
| prev_priv | 0 | 0（目标特权级） |
| retpc | 0x80010a | 0x80010a |
| env->mstatus | 0xa000460a2 | 0xa000460a2 |

CPU特权级由1变为0，证明QEMU正确模拟了sret指令从S态返回U态的过程。

在此之前，相关mstatus状态位已经完成更新，因此执行特权级切换函数前后mstatus保持一致。

结合gdb-multiarch的调试结果，用户程序成功从0x80010a继续执行，完成了系统调用的完整返回过程。

#### 6. TCG指令翻译机制分析

TCG（Tiny Code Generator）是QEMU使用的动态二进制翻译机制。

由于本实验的宿主机使用x86-64体系结构，而ucore运行于RISC-V体系结构，宿主机CPU不能直接执行RISC-V机器指令，因此需要QEMU将客户机指令转换为宿主机可以执行的机器代码。

QEMU以翻译块（Translation Block，简称TB）为基本单位组织指令翻译和执行。

通过源码搜索找到以下关键函数：

| 函数 | 所在文件 | 主要作用 |
|------|----------|----------|
| translator_loop() | QEMU通用翻译框架 | 组织翻译块中的指令翻译 |
| riscv_tr_translate_insn() | target/riscv/translate.c | 处理RISC-V指令翻译 |
| decode_opc() | target/riscv/translate.c | 指令译码 |
| trans_ecall() | target/riscv/insn_trans/trans_privileged.c.inc | 生成ecall对应的异常操作 |
| trans_sret() | target/riscv/insn_trans/trans_privileged.c.inc | 生成sret对应的辅助函数调用 |
| cpu_tb_exec() | accel/tcg/cpu-exec.c | 执行已经生成的翻译块 |

**（1）ecall指令翻译**

QEMU中ecall指令的翻译函数如下：

```c
static bool trans_ecall(DisasContext *ctx, arg_ecall *a)
{
    /* always generates U-level ECALL, fixed in do_interrupt handler */
    generate_exception(ctx, RISCV_EXCP_U_ECALL);
    return true;
}
```

该函数统一生成用户级环境调用异常对应的操作，再由运行阶段的异常处理函数根据实际特权级进一步确定异常类型。

这也解释了实验中仅使用异常编号8设置断点时，会提前捕获到S态环境调用的现象。

因此，在调试过程中还需要根据env->priv判断CPU当前所处的特权级。

**（2）sret指令翻译**

QEMU中的sret指令翻译函数包含以下核心逻辑：

```c
decode_save_opc(ctx, 0);
translator_io_start(&ctx->base);
gen_update_pc(ctx, 0);
gen_helper_sret(cpu_pc, tcg_env);
exit_tb(ctx);
ctx->base.is_jmp = DISAS_NORETURN;
```

其中，gen_helper_sret()负责在TCG翻译阶段生成调用helper_sret()的中间代码。

helper_sret()则在生成的宿主机代码实际执行时，完成特权级合法性检查、状态恢复及返回地址计算。

由于sret会改变CPU执行状态及后续执行地址，因此需要结束当前翻译块，并根据更新后的CPU状态继续执行后续指令。

**（3）TCG整体执行流程**

    RISC-V客户机指令
             ↓
    translator_loop()
             ↓
    riscv_tr_translate_insn()
             ↓
    decode_opc()
             ↓
    对应的指令翻译函数
        ┌────┴────┐
        ↓         ↓
    trans_ecall  trans_sret
        ↓         ↓
    生成异常操作  生成helper调用
        └────┬────┘
             ↓
    TCG中间表示及宿主机代码生成
             ↓
    cpu_tb_exec()
             ↓
    执行翻译后的宿主机机器代码
             ↓
    更新模拟CPU状态

在本次实验中，ecall通过QEMU异常处理机制实现从U态进入S态，sret通过helper_sret()实现从S态返回U态。

通过阅读相关源码，可以理解QEMU并不是直接执行客户机特权指令，而是通过动态翻译及辅助函数模拟其对应的硬件行为。

本次TCG部分完成的是源码层面的翻译与执行机制分析，未对生成的宿主机机器代码逐条进行动态跟踪。

#### 7. 调试过程中的问题与收获

本次双GDB联合调试主要遇到了以下具有代表性的问题。

**问题一：无法在用户态函数中设置有效断点。**

原因是最初加载的bin/kernel只提供内核程序的调试信息，没有加载独立用户程序的符号表。

解决方法是使用add-symbol-file加载obj/__user_exit.out，随后即可根据用户程序函数名、源代码位置及指令地址设置断点。

**问题二：两个GDB终端无法同时执行命令。**

当普通GDB暂停QEMU时，整个模拟器的执行被暂停，因此gdb-multiarch可能处于等待状态。

通过区分宿主机调试器和客户机调试器的职责，并根据断点命中情况依次恢复执行，解决了两个调试器之间的运行协调问题。

**问题三：异常编号为8，但CPU处于S态。**

通过阅读trans_ecall()源码发现，QEMU在指令翻译阶段统一生成用户级环境调用异常，再在后续异常处理中确定实际异常类型。

因此，将CPU特权级加入断点条件，避免捕获内核态的环境调用。

**问题四：使用finish后无法准确观察sret完成的特权级变化。**

最初使用finish时，GDB停在QEMU的CPU执行控制流程中，观察位置不够精确。

随后阅读helper_sret()源码，在riscv_cpu_set_mode()对应的源代码位置设置断点，使用next观察调用前后的env->priv，最终准确获得特权级由1变为0的实验结果。

通过上述调试，进一步认识到复杂系统中的错误定位需要结合源代码、实际运行状态、寄存器信息以及函数调用关系进行分析，不能仅根据单个变量或程序输出判断系统功能是否正确。

---

### Challenge 1：实现Copy on Write（COW）机制

**负责人：** 2413467-徐熙凯

普通 fork 的 eager 路径会立即分配并复制全部已映射用户页。默认 COW 路径先建立独立页表、共享物理页，仅对原来可写的用户页清除 PTE_W 并设置软件位 `PTE_COW=0x100`。真正只读页保持只读且没有 COW 标记。重复 fork 时保留已有 COW 状态，每增加一条映射增加一次页引用。

父页写权限在子映射建立成功后撤销，并刷新父地址对应 TLB。若后续复制失败，目标 mm 被回收，父映射可保留安全的只读 COW 状态，之后独占写入时直接恢复权限。

```mermaid
stateDiagram-v2
    PrivateWritable --> SharedCOW: fork，清 W、设 COW、增加引用
    SharedCOW --> SharedCOW: 再次 fork，增加引用
    SharedCOW --> PrivateWritable: 写入且引用大于 1，复制新页
    SharedCOW --> PrivateWritable: 写入且引用等于 1，原页恢复写权限
    SharedCOW --> Unmapped: 解除映射，引用减一
    PrivateWritable --> Unmapped: 解除映射，最后引用时释放
    SharedCOW --> SharedCOW: 分配失败，保持原映射
```

`cow_resolve()` 要求地址在可写 VMA 中，并对应有效、用户可访问、只读且标有 COW 的表项。引用大于 1 时申请新页、复制内容、通过 page_insert 更新映射，旧页引用减少；引用为 1 时直接清 COW、恢复 W。失败返回负错误码，原映射保持有效。异常处理成功后返回原指令重试。TLB 更新带内存约束，避免编译器把页表写入移到失效操作之后。

`copy_to_user()` 在 memcpy 前检查用户区间及溢出，对每个目标页预先处理 COW，并检查有效、可写映射。用户写入和内核代写都维护页面隔离。当前同步策略覆盖本实验单 hart，复制和修复期间使用本地中断保护；多核还需要页表/页引用同步及跨核 TLB shootdown。

Dirty COW 是 Linux 私有只读映射 COW 处理中的竞争条件，允许越过只读限制，原始背景见 [Dirty COW 项目说明](https://dirtycow.ninja/)。本实验未实现 Linux 的 madvise、文件页缓存与相应页固定接口，因此不能复现完整 CVE-2016-5195。隔离测试演示同类危险操作：绕过用户 PTE，直接通过内核直映射修改共享物理页，父映射也观察到变化。恢复测试数据后，通过 copy_to_user 写入另一共享映射，验证先拆分再写入，父页保持原内容；真正只读映射的写入被拒绝。这是简化的权限绕过模型与回归验证，完整竞态复现仍受接口和多核能力限制。

测试代码为 `code/tools/test_lab5_b.c`，复现入口为 `code/tools/check_lab5_b.py`，结果见[成员 B 验证记录](verification/lab5-b-verification.txt)。用户态 `code/user/cowtest.c` 另行覆盖重复 fork、两页数据隔离、子进程退出值与等待，已通过编译，待 C 完成装载、退出和等待后运行。

---

### Challenge 2：用户程序装载机制分析

**负责人：** 2413533-蔡芷涵

#### （1）用户程序何时被预先加载到内存中

本实验中的用户程序在编译和链接阶段就已经被嵌入内核镜像。Makefile 首先将 user 目录中的用户程序与相应的用户库链接，生成独立的 ELF 可执行文件，随后通过 --format=binary 参数将这些文件作为二进制数据链接到内核中，并生成 bin/ucore.img。

启动 QEMU 时，内核镜像被加载到物理地址 0x80200000。因此，用户程序的原始 ELF 数据在内核启动时就已经存在于物理内存中。

但此时用户程序还没有建立独立的用户地址空间。内核通过 proc_init() 创建 idleproc 和 initproc，随后由 init_main() 创建执行 user_main() 的内核线程。user_main() 通过 KERNEL_EXECVE 或 KERNEL_EXECVE2 获得嵌入内核的用户程序起始地址与大小，并调用 kernel_execve()、do_execve() 和 load_icode() 完成实际装载。

load_icode() 解析 ELF 程序头，为可加载段建立虚拟内存区域，分配物理页并复制程序内容，同时将 BSS 区域清零。随后建立用户栈，设置页表和 TrapFrame 中的用户栈指针、程序入口地址以及特权级相关状态，最终通过 sret 进入用户态执行。

因此，需要区分两个阶段：用户程序的原始二进制数据随内核镜像预先进入物理内存，而程序真正的用户地址空间是在 exec 装载过程中建立的。

#### （2）与常用操作系统加载机制的区别

本实验的 uCore 采用预先嵌入用户程序和主动分配页面的方式，在执行用户程序之前就完成程序可加载段的内存分配、内容复制和页表映射。

相比之下，Linux 等常用操作系统通常将可执行文件存储在文件系统中。当用户请求执行程序时，内核读取 ELF 文件信息，建立相应的虚拟内存区域，并可采用按需分页机制，在实际访问尚未驻留内存的页面时通过缺页异常完成页面装载。

此外，常用操作系统还支持文件映射、动态链接等更加完整的程序装载机制，而本实验主要关注用户进程创建、地址空间建立及用户态与内核态之间的切换。

#### （3）产生区别的原因

本实验尚未建立完整的文件系统和可执行文件按需装载机制，因此将用户程序直接嵌入内核镜像，可以减少对外部存储设备及复杂文件管理功能的依赖，使实验重点集中在进程管理、虚拟内存管理和特权级切换上。

常用操作系统需要支持大量独立程序，并在有限的物理内存条件下提高资源利用率。通过文件系统和按需分页机制，可以避免提前装载所有程序内容，减少不必要的内存占用，并支持更加灵活的程序执行方式。

---

## 五、测试与验证

**测试截图：**

### 1. 成员A测试与验证

#### （1）内核初始化及用户态ecall指令定位

![内核初始化及ecall指令定位](./images/1.png)

图1 内核初始化及用户态系统调用指令定位

图中左侧QEMU已经完成物理内存管理、页表及虚拟内存管理的相关初始化检查，并成功装载exit用户程序。

右侧gdb-multiarch通过单步执行观察系统调用封装函数依次向a0至a5寄存器加载参数，最终停在地址为0x800106的ecall指令之前。

该结果表明独立测试环境已经具备运行用户程序及进行系统调用调试的能力。

#### （2）ecall执行前的寄存器状态

![ecall执行前的寄存器状态](./images/2.png)

图2 系统调用参数及相关控制状态寄存器

通过info registers查看系统调用指令执行前的寄存器状态。

a0等于30，对应SYS_putc系统调用；a1等于73，对应ASCII字符I。

同时可以观察到用户栈指针sp以及异常入口地址stvec和内核栈相关寄存器sscratch。

该结果验证了用户态系统调用封装函数的参数传递方式。

#### （3）加载用户程序符号表及设置断点

![用户程序符号表加载及断点定位](./images/3.png)

图3 用户程序调试符号加载及ecall断点定位

在gdb-multiarch中设置地址断点0x800106，并通过add-symbol-file加载exit用户程序的调试符号。

图中显示GDB已经成功命中目标指令地址，并进入符号表加载确认阶段。

完成符号加载后，可以将用户程序地址与相应函数及源码位置建立对应关系，为后续联合调试提供条件。

#### （4）QEMU捕获用户态系统调用异常

![QEMU捕获用户态ecall异常](./images/4.png)

图4 双GDB联合捕获用户态系统调用异常

在右侧执行ecall指令后，左侧普通GDB成功进入QEMU的riscv_cpu_do_interrupt()函数。

实际观察到异常编号为0x8，env->pc为0x800106，env->priv为0。

上述结果表明本次捕获的是用户态环境调用异常，且左右两个调试器观察的是同一次系统调用。

#### （5）U态切换至S态验证

![用户态切换至内核态](./images/5.png)

图5 QEMU异常处理完成后的CPU状态

执行QEMU异常处理逻辑后，env->priv由0变为1，env->pc更新为0xffffffffc0200cdc。

与此同时，sepc保存原ecall指令地址0x800106，scause记录异常编号0x8。

该结果证明QEMU正确模拟了用户态环境调用异常进入内核态的硬件过程。

#### （6）sret执行前的CPU状态

![sret执行前的CPU状态](./images/6.png)

图6 helper_sret执行前的寄存器及返回地址

图中env->priv为1，表示CPU当前仍处于S态。

env->sepc为0x80010a，即ecall之后的第一条指令地址。

env->gpr[10]为0，表示本次系统调用返回值已经保存至a0寄存器。

该结果说明内核已经完成系统调用处理，并准备恢复用户程序的执行。

#### （7）TrapFrame及内核系统调用分发验证

![TrapFrame及syscall分发验证](./images/7.png)

图7 内核异常上下文及系统调用分发函数调试

通过在exception_handler()和syscall()中设置断点，观察TrapFrame、当前进程编号及系统调用参数。

在此次后续系统调用中，系统调用号为30，参数为32，当前用户进程PID为2。

进入syscall()时，异常返回地址已经由0x800106更新为0x80010a。

该结果验证了成员A实现的系统调用参数获取、异常返回地址更新及内核服务分发流程。

#### （8）S态切换至U态验证

![内核态切换至用户态](./images/8.png)

图8 helper_sret中特权级恢复过程

在QEMU的helper_sret()函数中，对riscv_cpu_set_mode()对应源码位置设置断点。

执行该函数之前，env->priv为1，prev_priv为0，retpc为0x80010a。

单步执行之后，env->priv变为0，返回地址保持不变。

该结果直接证明了CPU从S态切换至U态的过程，验证了系统调用返回机制。

#### （9）成员A测试结果汇总

| 测试项目 | 验证方式 | 测试结果 |
|----------|----------|----------|
| 本人负责的源文件 | 单独编译 | 通过 |
| 独立环境完整编译与链接 | make | 通过 |
| 物理内存管理初始化 | 内核运行及自检 | 通过 |
| 虚拟内存管理初始化 | 内核运行及自检 | 通过 |
| 用户程序装载 | exit用户程序运行 | 通过 |
| 系统调用参数传递 | GDB寄存器检查 | 通过 |
| 用户态ecall异常识别 | QEMU源码断点 | 通过 |
| U态至S态切换 | env->priv检查 | 通过 |
| 内核系统调用分发 | syscall()断点及TrapFrame检查 | 通过 |
| 异常返回地址更新 | epc与sepc检查 | 通过 |
| S态至U态切换 | helper_sret源码级调试 | 通过 |
| 用户程序恢复执行 | GDB指令地址检查 | 通过 |
| TCG指令翻译机制 | QEMU源码分析 | 已完成 |
| 正式仓库Makefile完整性 | Git差异检查 | 与Lab5初始提交一致 |

说明：

上述运行结果来自成员A的独立测试环境。该环境包含为完成双GDB调试而临时补充的基础模块及页表兼容性调整。

正式实验仓库中仅提交成员A负责的系统调用与异常处理代码，未提交独立测试环境中的临时实现。

因此，上述结果用于证明成员A相关功能在独立环境中的运行情况，不作为全组代码集成后的官方评分结果。

### 2. 成员B测试与验证

模块测试在 WSL、QEMU 4.1.1、SiFive GCC 10.2.0 上运行，测试副本创建于 `/tmp`。复现命令如下。

```bash
cd /mnt/e/os_team/lab5/OS48Team/code
source ~/.bashrc
python3 tools/check_lab5_b.py
```

脚本先记录正式工程构建结果，然后在临时副本加入独立测试入口，并对尚缺的 A/C 接口使用遇到即 panic 的测试边界。正式源码及老师评分脚本由该脚本保持原样。测试通过真实 Sv39 页表和 S 模式访问用户映射触发写保护异常，验证异常处理与重试；当前没有完整 U 模式 fork/exec/wait/exit 的运行成绩。

```text
[B eager copy isolation] PASS
[B COW repeated sharing] PASS
[B unsafe direct-map write model reproduced] PASS
[B COW allocation failure preserves mapping] PASS
[B COW hardware store fault and retry] PASS
[B kernel copy_to_user COW] PASS
[B last reference, read-only protection, invalid address] PASS
[B partial fork allocation failure cleanup] PASS
[B fork returns, process tree, dup_mmap, CLONE_VM] PASS
[B mapping and process resource reclamation] PASS
[B ALL COMPONENT TESTS] PASS
```

实际日志见[验证记录](verification/lab5-b-verification.txt)，其中同时记录了失败注入各阶段空闲页数，以及正式工程缺失符号。模块测试返回成功；整组默认构建仍在 proc_init、do_exit、do_execve、do_wait、do_yield、do_kill、print_pgdir 等符号处链接失败，因此当前不能提供整组 make grade 成绩。C 合入后需运行原始评分和 cowtest 用户程序，并观察全部用户进程退出后的资源回收。


### 3. 成员C测试与验证

#### （1）用户程序加载与执行测试

![hello测试结果](./images/lab5_hello.png)

hello 程序成功进入用户态运行，输出 Hello world!! 和当前进程 PID，最后正常退出，说明用户程序加载、执行及退出功能正常。

#### （2）BSS 段初始化测试

![testbss测试结果](./images/lab5_testbss.png)

testbss 程序完成 BSS 段初始化检查，并对越界访存行为进行测试。最终内核内存检查通过。

#### （3）进程主动让出 CPU 测试

![yield测试结果](./images/lab5_yield.png)

yield 程序通过系统调用主动让出 CPU，并在重新获得 CPU 后继续执行，完成五次循环，验证了进程主动调度功能。

#### （4）进程退出与等待测试

![exit测试结果](./images/lab5_exit.png)

父进程成功创建子进程，并通过 waitpid 等待子进程退出。测试最终通过，说明进程退出、等待及资源回收功能正常。

#### （5）进程终止测试

![waitkill测试结果](./images/lab5_waitkill.png)

waitkill 程序成功完成父子进程等待与终止操作，所有用户进程正常结束，内核内存检查通过。

### 4. 全组集成测试

**make qemu 运行结果：**

#### （1）内存回收问题的定位与修复

![SLOB修复前](./images/lab5_slob_before.png)

集成测试过程中，forktest 虽然能够成功执行，但最终内存检查失败。通过增加临时诊断输出，发现 SLOB 分配器缓存的完整空闲页由 1 页增加至 4 页，与空闲物理页减少 3 页的现象一致。

![SLOB修复后](./images/lab5_slob_after.png)

完善 SLOB 分配器对完整空闲页的回收机制后，重新运行 forktest，进程测试和内存检查均通过。确认修复有效后，移除临时诊断输出。

#### （2）写时复制功能集成验证

![cowtest测试结果](./images/lab5_cowtest.png)

cowtest 测试通过，说明写时复制机制能够正常工作，并与进程退出及内存资源回收功能正确配合。

**make grade 评分结果：**

![Lab5最终评分结果](./images/lab5_grade_full.png)

在完成各功能模块的集成及问题修复后，运行 make grade 进行最终验证。全部 13 项测试的结果检查和输出检查均通过，最终得分为 130/130。

---

## 六、实验总结与收获

### 对操作系统的理解

#### 成员A

**2413195-钟沁涵**

##### 1. 本实验中的重要知识点及其与操作系统原理的关系

| 实验知识点 | 对应的操作系统原理 | 理解与分析 |
|------------|--------------------|------------|
| 用户态与内核态 | CPU特权级与保护机制 | 用户程序运行在受限制的特权级，内核通过更高特权级管理系统资源，两者之间通过受控方式完成切换 |
| 系统调用 | 操作系统服务接口 | 系统调用是用户程序访问内核服务的统一入口，通过异常机制完成控制权转移 |
| ecall与sret | 陷入机制与异常返回机制 | ecall主动触发环境调用异常，sret根据保存的CPU状态返回相应特权级 |
| TrapFrame | 进程执行上下文 | 保存发生异常时的寄存器状态，为异常处理结束后恢复程序执行提供依据 |
| 用户栈与内核栈 | 进程运行环境与内核保护 | 用户程序使用用户栈，进入内核后切换至受保护的内核栈，避免直接依赖不可信的用户栈 |
| 系统调用表 | 内核服务分发机制 | 根据系统调用号选择对应的内核处理函数，实现统一接口与具体服务之间的映射 |
| sepc与scause | 异常现场记录 | 分别用于保存异常相关的程序计数器及异常原因 |
| sstatus与sscratch | 特权状态与上下文切换 | 保存和管理特权级、中断状态以及异常入口中的栈切换信息 |
| Sv39页表 | 虚拟内存与地址转换 | 通过多级页表实现虚拟地址到物理地址的转换，并利用页表权限提供访问保护 |
| TCG动态翻译 | 硬件虚拟化与体系结构模拟 | 通过软件翻译和辅助函数模拟客户机CPU指令行为，为操作系统提供可观察的运行平台 |

通过本实验，可以更加具体地理解用户程序与操作系统内核之间的关系。

系统调用并不是普通的函数调用。普通函数调用只改变程序执行位置，而系统调用还涉及CPU特权级切换、异常现场保存、栈切换以及内核服务分发等操作。

同时，CPU特权级切换与进程切换也并不相同。一次系统调用可以在不更换当前进程的情况下完成U态与S态之间的切换，而进程切换则需要改变当前运行进程及其执行上下文。

本实验中的双GDB调试将这些抽象原理与实际寄存器变化建立了联系，使系统调用、异常处理和上下文恢复的过程更加清晰。

##### 2. 操作系统原理中重要但本模块尚未完整体现的知识点

- 完整文件系统及文件描述符管理机制。
- 更复杂的进程间通信机制，例如管道、消息队列及共享内存。
- 多核处理器环境下的并发控制与同步机制。
- 现代操作系统中更加复杂的安全检查及权限管理机制。
- 更完整的抢占式调度、进程优先级及实时调度机制。
- 更丰富的用户程序运行环境及标准库支持。

这些功能在实际操作系统中具有重要作用，但本模块主要关注用户态系统调用接口、异常处理及特权级切换机制，因此尚未对上述功能进行完整实现和验证。

#### 成员B

**2413467-徐熙凯**

fork 复制 PCB、栈和 trapframe，并建立父子关系；独立页表和 COW 物理页共享共同保持进程地址空间语义。VMA 表示合法区域与逻辑权限，PTE 表示硬件当前权限，二者在 COW 时允许出现“VMA 可写、PTE 暂时只读”。页引用计数决定拆分或恢复写权限，也决定最后解除映射时能否释放。缺页异常处理通过修复映射后重试指令完成按需复制。本实验尚未涉及文件映射、交换、多核 TLB 协调及完整 Linux Dirty COW 竞态模型。

#### 成员C

**2413533-蔡芷涵**

通过本次实验，我进一步理解了用户进程从创建、加载、运行到退出的完整生命周期。用户程序的执行不仅需要建立独立的虚拟地址空间，还需要完成 ELF 文件解析、用户栈初始化以及 TrapFrame 的设置，从而实现从内核态到用户态的正确切换。

在实现进程退出、等待和终止功能的过程中，我认识到进程状态管理、父子进程关系及资源回收之间存在紧密联系。进程功能正确并不意味着资源管理一定正确，forktest 中出现的 SLOB 缓存页问题也体现了这一点。

### AI 协作开发的经验

#### 成员A

本次实验使用AI辅助完成了系统调用功能设计、异常处理代码分析、独立测试环境搭建以及双GDB调试。

在实验初期，通过向AI提供实验指导书、已有代码框架、寄存器使用约定及模块接口，明确了系统调用实现的功能边界。

相比仅要求AI生成代码，提供完整的Spec、已有数据结构和具体修改限制，更有利于获得与实验框架兼容的实现方案。

在实验调试过程中，AI能够根据编译错误、运行输出及GDB寄存器状态提供分析思路，但其生成的方案并不一定能够直接适用于当前环境。

例如，在独立测试环境中迁移旧实验代码时，出现了新旧实验接口不一致、指令集扩展兼容性及页表权限位不符合规范等问题。

针对这些问题，需要进一步向AI提供实际错误信息、相关源代码及调试结果，逐步缩小错误范围，并通过重新编译和实际运行验证解决方案。

在双GDB调试过程中，最初仅根据异常编号设置断点，无法准确区分用户态与内核态的环境调用。通过进一步阅读QEMU源码，明确异常编号在翻译阶段与执行阶段的处理关系，最终设计出更加精确的条件断点。

此外，最初通过finish观察sret返回结果的方法不够准确。结合实际运行位置及helper_sret()源码，改为在特权级切换函数对应位置设置断点，最终得到了明确的实验结果。

本次AI协作开发的主要收获如下：

1. 提示词应明确功能规格、已有接口、运行环境及禁止修改的文件范围。
2. AI生成的实现需要通过编译、运行和调试进行验证，不能直接将生成结果视为正确结果。
3. 面对复杂运行错误，应优先收集寄存器、函数调用栈及实际源码等证据。
4. 多人协作开发时，可以通过独立测试环境降低模块之间的开发依赖，但应严格区分正式代码与临时测试代码。
5. 使用AI辅助开发的同时，还需要主动理解代码背后的操作系统原理，才能准确判断实现方案的合理性。

通过本次实验，不仅完成了用户态系统调用功能的独立验证，还进一步掌握了利用AI、GDB及源码分析相结合的方式定位操作系统底层问题的方法。

#### 成员B

**2413467-徐熙凯** 提示词先提供现有接口与分工，再列出普通复制、COW、真正只读页、重复 fork、分配失败和内核写用户地址等验收条件。实现后将代码与原理对应，使用真实页表和故障注入核查。分配失败测试揭示了中间页表泄漏，说明正常路径成功不足以证明资源回收正确；通过修复清理路径并复测四个阶段定位问题。与队友协作时记录依赖和当前缺失函数，模块结果与用户态集成结果按实际运行条件填写。

#### 成员C

**2413533-蔡芷涵** 本次实验采用人工操作与 AI 辅助分析相结合的方式。AI 根据实验指导书、现有代码和测试输出提出实现及修改建议，我在 VSCode 中逐步修改代码，并通过实际编译与运行验证结果。

在排查问题时，不能仅根据评分结果判断代码是否存在错误，还需要区分工具链兼容问题、测试输出匹配问题和实际功能问题。通过逐步定位、增加诊断信息和重新验证，最终在不修改评分脚本的情况下取得了 130/130 的测试成绩。

---