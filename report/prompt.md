# Lab5 用户程序实验 AI 提示词记录

## 成员一（成员A）

**学号：** 2413195

**提示词：**

本实验基于RISC-V 64位ucore框架，需要在Lab4内核线程的基础上实现用户态系统调用功能。请结合实验指导书及现有代码，分析kern/syscall/syscall.c、kern/trap/trap.c和kern/trap/trapentry.S三个文件之间的关系，明确各文件的功能规格、输入输出、依赖接口及需要满足的边界条件。要求保持已有函数签名和数据结构不变，不修改其他成员负责的模块、Makefile及官方评分脚本。

**AI回答：**

系统调用功能可以划分为三个相互配合的部分。

1. kern/trap/trapentry.S负责异常入口、栈切换及上下文保存与恢复。用户态发生异常时，需要切换到内核栈，并将通用寄存器及相关控制状态寄存器保存至TrapFrame。

2. kern/trap/trap.c负责识别异常类型。当异常原因为CAUSE_USER_ECALL时，需要更新异常返回地址，并调用内核系统调用分发函数。

3. kern/syscall/syscall.c负责读取当前进程的TrapFrame，根据系统调用号查找相应的处理函数，传递参数并保存返回值。

系统调用的主要接口约定如下：

- a0寄存器保存系统调用号。
- a1至a5寄存器保存系统调用参数。
- current->tf用于访问当前进程的异常上下文。
- 系统调用返回值通过TrapFrame中的a0字段返回用户程序。
- 进程管理的具体操作由do_fork、do_exit、do_wait、do_execve等已有接口负责。

实现时应保证系统调用号合法、处理函数存在、寄存器保存与恢复顺序一致，并确保异常返回地址正确。

本模块只负责系统调用入口、参数传递及异常处理，不应重复实现其他成员负责的进程管理和内存管理功能。

---

**提示词：**

根据现有的TrapFrame结构、系统调用号定义以及RISC-V寄存器约定，分析syscall()函数的实现步骤。同时说明用户态执行ecall后，SAVE_ALL与RESTORE_ALL应如何利用sscratch、sp和sstatus完成用户栈与内核栈的切换。重点解释为什么异常返回地址需要增加4字节，以及如何保证系统调用返回值正确传递给用户程序。

**AI回答：**

syscall()函数的实现应遵循以下步骤：

1. 通过current->tf获取当前进程的TrapFrame。
2. 从tf->gpr.a0中读取系统调用号。
3. 判断系统调用号是否超出系统调用表范围，以及对应处理函数是否为空。
4. 从tf->gpr.a1至tf->gpr.a5提取系统调用参数。
5. 调用系统调用表中的对应处理函数。
6. 将处理结果写入tf->gpr.a0。

其逻辑框架如下：

```c
void syscall(void)
{
    // 获取当前进程的TrapFrame

    // 读取系统调用号

    // 检查系统调用号及对应处理函数

    // 提取系统调用参数

    // 调用对应的内核服务函数

    // 将返回值写入TrapFrame
}
```

用户态执行ecall后，CPU进入内核态，但不会自动完成全部通用寄存器的保存，因此需要由trapentry.S中的SAVE_ALL宏完成异常现场保存。

用户态运行期间，sscratch保存内核栈相关地址。进入异常处理流程时，可以通过交换sp与sscratch完成栈切换，并保存原用户栈指针。

进入内核后的异常处理过程中，应按照已有约定处理sscratch，保证内核态再次发生异常时不会错误切换栈空间。

恢复上下文时，RESTORE_ALL需要根据sstatus中的SPP位判断返回目标特权级，并恢复相应的栈指针和寄存器。

由于ecall是一条4字节的指令，而异常发生时sepc保存的是ecall自身的地址，因此需要在异常处理过程中执行：

```c
tf->epc += 4;
```

否则系统调用完成后会再次执行同一条ecall指令。

系统调用的返回值写入TrapFrame中的a0字段后，RESTORE_ALL会将其恢复至CPU的a0寄存器，从而完成返回值传递。

---

**提示词：**

目前本人负责的syscall.c、trap.c和trapentry.S已经通过单独编译，但由于其他成员的模块尚未完成，整个工程存在基础函数缺失和链接错误。如何建立独立测试环境，在不覆盖队友代码、不修改正式Makefile及评分脚本的前提下完成个人功能验证？

独立环境补充基础代码后，程序在check_pgdir() succeeded!之后发生异常。GDB显示异常出现在check_boot_pgdir()中的strcpy((void *)0x100, str)。请结合Lab4的页表实现、Lab5源码及QEMU的Sv39页表遍历逻辑分析原因。

**AI回答：**

可以将当前实验代码复制至正式仓库之外的独立目录，例如lab5_A_test。

参考Lab2至Lab4已经完成的代码，临时补充物理内存管理、虚拟内存管理、进程管理及调度等基础功能，使独立环境能够完成完整编译和运行。

所有临时实现均应与正式仓库隔离，不应提交至GitHub的lab5分支。

对于当前的页表异常，需要重点区分软件检查页表与CPU实际执行地址转换的区别。

check_pgdir()主要通过软件访问页表结构，检查页表项、页面映射关系及引用计数。

check_boot_pgdir()中的strcpy()则需要CPU实际通过MMU完成虚拟地址转换，因此能够暴露硬件页表遍历过程中存在的问题。

Lab5原始代码使用了如下方式构造非叶页表项：

```c
*pdep1 = pte_create(page2ppn(page), PTE_U | PTE_V);
```

而QEMU的页表遍历源码中存在如下判断：

```c
if (pte & (PTE_D | PTE_A | PTE_U | PTE_ATTR)) {
    return TRANSLATE_FAIL;
}
```

这说明非叶页表项中的D、A、U等保留位设置不当时，QEMU会拒绝此次地址转换。

因此，应参考Lab4中非叶页表项的构造方式，使非叶项保留有效位和下一级页表的物理页号，并避免设置不合法的权限位。

另外，在开启分页后的短暂启动阶段，还需要检查低地址恒等映射是否存在，避免CPU尚未跳转至高虚拟地址时发生取指异常。

上述兼容性调整仅用于独立测试环境。由于独立环境中的一条页表自检断言也需要与非叶项规范保持一致，因此该环境的运行结果不能代替正式的make grade评分结果。

修复后应重新编译，并通过内核自检和用户程序运行验证相关功能。

---

**提示词：**

实验指导书要求使用双GDB观察ecall指令如何被QEMU处理。目前系统安装的QEMU缺少完整的源码调试信息，请设计联合调试方案，说明如何分别调试QEMU模拟器和其中运行的ucore，如何加载用户程序符号表，以及如何准确捕获用户态ecall产生的异常。

**AI回答：**

双GDB调试需要分别观察宿主机和客户机两个层次。

第一个GDB用于调试QEMU模拟器本身，需要使用包含调试信息的QEMU可执行文件。

第二个GDB使用gdb-multiarch，通过QEMU提供的远程调试接口调试RISC-V内核及用户程序。

启动QEMU时添加-s和-S参数，使QEMU监听GDB远程调试端口，并在模拟CPU开始执行前暂停。

客户机GDB通过以下命令建立连接：

```gdb
set architecture riscv:rv64
target remote localhost:1234
```

由于bin/kernel主要提供内核符号信息，因此需要额外加载用户程序的符号表：

```gdb
add-symbol-file obj/__user_exit.out
```

在用户态系统调用封装函数中设置断点，通过反汇编及单步执行定位ecall指令。

```gdb
display/i $pc
si
info registers pc a0 a1
```

本次实验中，ecall指令地址为0x800106，可以直接设置地址断点。

在宿主机GDB中，对riscv_cpu_do_interrupt()设置条件断点：

```gdb
break riscv_cpu_do_interrupt if cs->exception_index == 8 && ((RISCVCPU *)cs)->env.priv == 0
```

不能仅使用异常编号8作为判断条件，因为QEMU在翻译ecall时会统一生成用户级环境调用异常，随后再根据实际特权级确定异常类型。

加入env.priv等于0的条件，可以避免提前捕获内核态ecall。

命中目标断点后，检查exception_index、env->pc、env->priv、env->sepc和env->scause等变量，即可观察用户态进入内核态的过程。

当宿主机GDB暂停QEMU时，客户机GDB处于等待状态属于正常现象，应先完成宿主机侧的检查，再恢复QEMU执行。

---


**提示词：**

已经通过双GDB观察到ecall执行前env->priv为0，异常处理完成后env->priv为1，sepc为0x800106，scause为8。现在需要验证sret如何恢复用户态。

在helper_sret()中执行finish后，GDB停在cpu_exec_setjmp()附近，此时读取的priv仍然为1。请分析这一调试方法的问题，并结合QEMU 10.2.1中helper_sret()的源码设计更加准确的特权级恢复验证方案。

**AI回答：**

finish命令最终停留在QEMU的CPU执行控制流程中，没有准确停在特权级更新完成的位置，因此该位置读取的priv不能直接用于判断sret是否成功返回用户态。

应阅读helper_sret()内部源码，定位真正修改模拟CPU特权级的语句。

其核心处理步骤包括：

1. 检查当前特权级是否允许执行sret。
2. 从sepc获取异常返回地址。
3. 从mstatus的SPP字段获取目标特权级。
4. 根据SPIE恢复SIE，并更新相关状态位。
5. 调用riscv_cpu_set_mode()切换特权级。
6. 返回计算得到的目标地址。

在本次使用的QEMU 10.2.1源码中，关键语句位于target/riscv/op_helper.c第352行：

```c
riscv_cpu_set_mode(env, prev_priv, prev_virt);
```

因此可以设置如下条件断点：

```gdb
break op_helper.c:352 if env->sepc == 0x80010a && env->priv == 1
```

命中断点后读取：

```gdb
p env->priv
p prev_priv
p/x retpc
p/x env->mstatus
```

执行next后再次读取相关变量，比较特权级变化。

本次实验实际观察结果为：

| 变量 | 执行前 | 执行后 |
|------|--------|--------|
| env->priv | 1 | 0 |
| retpc | 0x80010a | 0x80010a |
| env->mstatus | 0xa000460a2 | 0xa000460a2 |

该结果说明CPU成功从S态切换至U态。

mstatus保持不变是因为相关状态位在调用特权级切换函数之前已经完成更新。

结合客户机GDB中用户程序继续执行的结果，可以验证系统调用返回机制的正确性。

---


**提示词：**

实验指导书还要求分析QEMU在执行ecall和sret指令前的TCG指令翻译过程。请根据QEMU 10.2.1中的trans_ecall()、trans_sret()、riscv_cpu_do_interrupt()和helper_sret()等源码，说明翻译阶段与执行阶段的区别，并总结本次实验需要保留哪些验证依据，避免将独立测试结果误认为官方评分结果。

**AI回答：**

TCG（Tiny Code Generator）是QEMU用于动态二进制翻译的机制，能够将客户机的RISC-V指令转换为宿主机可以执行的机器代码。

QEMU以翻译块（Translation Block，TB）为基本单位组织指令翻译，其主要流程如下：

    RISC-V客户机指令
            ↓
    translator_loop()
            ↓
    riscv_tr_translate_insn()
            ↓
    decode_opc()
            ↓
    对应的指令翻译函数
            ↓
    TCG中间表示
            ↓
    宿主机机器代码
            ↓
    cpu_tb_exec()

ecall和sret的翻译函数均位于：

target/riscv/insn_trans/trans_privileged.c.inc

对于ecall，trans_ecall()通过generate_exception()生成对应的异常操作：

```c
generate_exception(ctx, RISCV_EXCP_U_ECALL);
```

当翻译后的代码实际执行时，QEMU进入相应的异常处理流程，由riscv_cpu_do_interrupt()根据CPU状态处理异常，更新特权级、异常原因、异常返回地址及程序计数器。

对于sret，trans_sret()通过以下操作生成辅助函数调用：

```c
gen_helper_sret(cpu_pc, tcg_env);
exit_tb(ctx);
```

其中，gen_helper_sret()属于翻译阶段，负责生成调用辅助函数的中间代码。

helper_sret()属于执行阶段，真正完成模拟CPU状态恢复、特权级切换及返回地址计算。

由于sret会改变CPU执行状态及后续指令地址，因此需要结束当前翻译块，按照更新后的CPU状态继续执行。

本次实验应保留以下验证依据：

1. 本人负责的三个源代码文件的编译结果。
2. 独立测试环境中的内核初始化及用户程序运行结果。
3. ecall执行前的寄存器和系统调用参数。
4. QEMU异常处理函数中U态至S态的切换结果。
5. TrapFrame参数及syscall()分发过程。
6. helper_sret()中S态至U态的切换结果。
7. 用户程序恢复执行的指令地址。
8. 正式仓库Makefile的Git差异检查结果。

目前可以确认系统调用模块在独立测试环境中完成了相关功能验证，TCG部分完成了源码层面的机制分析。

由于独立测试环境包含临时补充的其他功能模块及兼容性调整，不能将其运行结果作为全组官方评分结果。待其他成员完成代码并集成后，应在正式lab5分支中进行完整的make grade测试。

---

## 成员二（成员B）



---

## 成员三（成员C）



---

## 成员 B · 2413467-徐熙凯

以下内容按本次实际需求、实现约束和测试结果整理。

**我的提示词**

- **任务目标**　阅读 Lab5 指导书与分工，克隆 lab5 并核对 A 的提交，完成成员 B 的用户进程复制及 COW，测试后上传对应分支。
- **依赖依据**　proc_struct、mm/VMA、trapframe、现有页表接口、Lab4 创建流程、A 的系统调用和双向 Trap 入口。
- **预期结果**　父进程获得 PID，子进程返回零；普通复制独立，COW 先共享后拆分；失败可回收。
- **实现约束**　保留接口与实验标记，模块三填写 2413467，使用已验证的 Lab2/4 依赖，保留队友的模块说明。

**AI 回答**

A 的系统调用和 Trap 已提交，C 的装载、退出、等待等仍为空。B 在 do_fork 中组织 PCB、独立内核栈、进程树及现场，copy_mm 区分内核线程、CLONE_VM 和复制 mm。dup_mmap 复制 VMA，copy_range 保留逐页复制路径并支持 COW。复制时减少写权限、增加引用并刷新 TLB；写异常用 tval 定位，只处理可写 VMA 中明确标记为 COW 的用户页。

**实现与测试要求整理**

- **任务目标**　验证普通复制、重复共享、写入隔离、只读权限、内核代写及失败清理，补充 COW 状态转换和安全分析。
- **依赖依据**　QEMU 真实 Sv39 页表、store page fault、copy_to_user 和物理页分配器。
- **预期结果**　共享期不复制数据页，写入后父页内容不变，最后引用恢复原页，失败后页数及进程树保持一致。
- **实现约束**　测试在临时副本中运行，缺失的 A/C 接口遇到即报错；完整用户态流程以队友模块合入后的验证为准。

**AI 回答与迭代记录**

首次编译修正了 Lab5 的 tval 字段、迁移 free_area 的链接属性及函数返回类型。失败注入随后发现部分页表创建失败时原 exit_range 漏回收空中间页表，修正清理逻辑后，四个失败阶段页数恢复原值。普通页复制、三方共享、写保护异常重试、copy_to_user、只读拒绝、父子返回值及进程关系检查均通过。

参考 dirtycow.ninja 的 COW 权限竞态说明，在隔离测试中用不安全直映射写入演示共享页被修改，再验证受保护的 copy_to_user 会先拆分，真正只读页拒绝写入。该演示覆盖权限绕过类型，Linux 完整漏洞所需接口和竞态模型尚未实现。COW 状态图、完整测试条件与输出已写入 report.md。用户态 cowtest 已编译，实际 exec/fork/wait/exit 运行需等待 C 模块。A 的 sys_pgdir 还缺少 print_pgdir 实现，整组工程当前链接失败，尚无完整评分。
