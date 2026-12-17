#include <proc.h>
#include <kmalloc.h>
#include <string.h>
#include <sync.h>
#include <pmm.h>
#include <error.h>
#include <sched.h>
#include <elf.h>
#include <vmm.h>
#include <trap.h>
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <unistd.h>

/* ------------- process/thread mechanism design&implementation -------------
(an simplified Linux process/thread mechanism )
introduction:
  ucore implements a simple process/thread mechanism. process contains the independent memory sapce, at least one threads
for execution, the kernel data(for management), processor state (for context switch), files(in lab6), etc. ucore needs to
manage all these details efficiently. In ucore, a thread is just a special kind of process(share process's memory).
------------------------------
process state       :     meaning               -- reason
    PROC_UNINIT     :   uninitialized           -- alloc_proc
    PROC_SLEEPING   :   sleeping                -- try_free_pages, do_wait, do_sleep
    PROC_RUNNABLE   :   runnable(maybe running) -- proc_init, wakeup_proc,
    PROC_ZOMBIE     :   almost dead             -- do_exit

-----------------------------
process state changing:

  alloc_proc                                 RUNNING
      +                                   +--<----<--+
      +                                   + proc_run +
      V                                   +-->---->--+
PROC_UNINIT -- proc_init/wakeup_proc --> PROC_RUNNABLE -- try_free_pages/do_wait/do_sleep --> PROC_SLEEPING --
                                           A      +                                                           +
                                           |      +--- do_exit --> PROC_ZOMBIE                                +
                                           +                                                                  +
                                           -----------------------wakeup_proc----------------------------------
-----------------------------
process relations
parent:           proc->parent  (proc is children)
children:         proc->cptr    (proc is parent)
older sibling:    proc->optr    (proc is younger sibling)
younger sibling:  proc->yptr    (proc is older sibling)
-----------------------------
related syscall for process:
SYS_exit        : process exit,                           -->do_exit
SYS_fork        : create child process, dup mm            -->do_fork-->wakeup_proc
SYS_wait        : wait process                            -->do_wait
SYS_exec        : after fork, process execute a program   -->load a program and refresh the mm
SYS_clone       : create child thread                     -->do_fork-->wakeup_proc
SYS_yield       : process flag itself need resecheduling, -- proc->need_sched=1, then scheduler will rescheule this process
SYS_sleep       : process sleep                           -->do_sleep
SYS_kill        : kill process                            -->do_kill-->proc->flags |= PF_EXITING
                                                                 -->wakeup_proc-->do_wait-->do_exit
SYS_getpid      : get the process's pid

*/

// the process set's list
list_entry_t proc_list;

#define HASH_SHIFT 10
#define HASH_LIST_SIZE (1 << HASH_SHIFT)
#define pid_hashfn(x) (hash32(x, HASH_SHIFT))

// has list for process set based on pid
static list_entry_t hash_list[HASH_LIST_SIZE];

// idle proc
struct proc_struct *idleproc = NULL;
// init proc
struct proc_struct *initproc = NULL;
// current proc
struct proc_struct *current = NULL;

static int nr_process = 0;

void kernel_thread_entry(void);
void forkrets(struct trapframe *tf);
void switch_to(struct context *from, struct context *to);

//lab4 migrated from team Lab4
void
proc_run(struct proc_struct *proc)
{
    if (proc != current)
    {
        bool intr_flag;
        local_intr_save(intr_flag);

        struct proc_struct *prev = current;
        current = proc;

        write_csr(satp,
                  ((uintptr_t)SATP_MODE_SV39 << 60) |
                  (proc->pgdir >> RISCV_PGSHIFT));
        flush_tlb();

        switch_to(&(prev->context), &(proc->context));

        local_intr_restore(intr_flag);
    }
}
void
cpu_idle(void)
{
    while (1)
    {
        if (current->need_resched)
        {
            schedule();
        }
    }
}

//lab6 function1-1 2413195 update alloc_proc 
static struct proc_struct *
alloc_proc(void)
{
    struct proc_struct *proc =
        kmalloc(sizeof(struct proc_struct));

    if (proc != NULL)
    {
        // 初始化 PCB 的基本信息
        proc->state = PROC_UNINIT;
        proc->pid = -1;
        proc->runs = 0;
        proc->kstack = 0;
        proc->need_resched = 0;

        // 初始化进程关系与内存管理信息
        proc->parent = NULL;
        proc->mm = NULL;

        memset(&(proc->context), 0,
               sizeof(struct context));

        proc->tf = NULL;
        proc->pgdir = boot_pgdir_pa; //初始使用内核启动页表
        proc->flags = 0;

        memset(proc->name, 0, sizeof(proc->name));

        //在后续真正把进程加入运行队列之前，我们就可以判断这个节点是否已经初始化、是否处于独立状态(自己的2个指针都指向自己)
        list_init(&(proc->list_link));
        list_init(&(proc->hash_link));

        proc->exit_code = 0;
        proc->wait_state = 0;

        proc->cptr = NULL;
        proc->yptr = NULL;
        proc->optr = NULL;

        // Lab6：初始化 RR 调度相关字段
        proc->rq = NULL;
        list_init(&(proc->run_link));
        proc->time_slice = 0;

        // Lab6：初始化 Stride 调度相关字段
        skew_heap_init(&(proc->lab6_run_pool));
        proc->lab6_stride = 0;
        proc->lab6_priority = 1;
        // Lab6 Challenge 1: SJF initialization
        proc->sjf_estimate = 0;
        proc->sjf_run_ticks = 0;
        proc->cfs_vruntime = 0;
    }

    return proc;
}
// set_proc_name - set the name of proc
char *
set_proc_name(struct proc_struct *proc, const char *name)
{
    memset(proc->name, 0, sizeof(proc->name));
    return memcpy(proc->name, name, PROC_NAME_LEN);
}

// get_proc_name - get the name of proc
char *
get_proc_name(struct proc_struct *proc)
{
    static char name[PROC_NAME_LEN + 1];
    memset(name, 0, sizeof(name));
    return memcpy(name, proc->name, PROC_NAME_LEN);
}

// set_links - set the relation links of process
static void
set_links(struct proc_struct *proc)
{
    list_add(&proc_list, &(proc->list_link));
    proc->yptr = NULL;
    if ((proc->optr = proc->parent->cptr) != NULL)
    {
        proc->optr->yptr = proc;
    }
    proc->parent->cptr = proc;
    nr_process++;
}

// remove_links - clean the relation links of process
static void
remove_links(struct proc_struct *proc)
{
    list_del(&(proc->list_link));
    if (proc->optr != NULL)
    {
        proc->optr->yptr = proc->yptr;
    }
    if (proc->yptr != NULL)
    {
        proc->yptr->optr = proc->optr;
    }
    else
    {
        proc->parent->cptr = proc->optr;
    }
    nr_process--;
}

// get_pid - alloc a unique pid for process
static int
get_pid(void)
{
    static_assert(MAX_PID > MAX_PROCESS);
    struct proc_struct *proc;
    list_entry_t *list = &proc_list, *le;
    static int next_safe = MAX_PID, last_pid = MAX_PID;
    if (++last_pid >= MAX_PID)
    {
        last_pid = 1;
        goto inside;
    }
    if (last_pid >= next_safe)
    {
    inside:
        next_safe = MAX_PID;
    repeat:
        le = list;
        while ((le = list_next(le)) != list)
        {
            proc = le2proc(le, list_link);
            if (proc->pid == last_pid)
            {
                if (++last_pid >= next_safe)
                {
                    if (last_pid >= MAX_PID)
                    {
                        last_pid = 1;
                    }
                    next_safe = MAX_PID;
                    goto repeat;
                }
            }
            else if (proc->pid > last_pid && next_safe > proc->pid)
            {
                next_safe = proc->pid;
            }
        }
    }
    return last_pid;
}



// forkret -- the first kernel entry point of a new thread/process
// NOTE: the addr of forkret is setted in copy_thread function
//       after switch_to, the current proc will execute here.
static void
forkret(void)
{
    forkrets(current->tf);
}

// hash_proc - add proc into proc hash_list
static void
hash_proc(struct proc_struct *proc)
{
    list_add(hash_list + pid_hashfn(proc->pid), &(proc->hash_link));
}

// unhash_proc - delete proc from proc hash_list
static void
unhash_proc(struct proc_struct *proc)
{
    list_del(&(proc->hash_link));
}

// find_proc - find proc frome proc hash_list according to pid
struct proc_struct *
find_proc(int pid)
{
    if (0 < pid && pid < MAX_PID)
    {
        list_entry_t *list = hash_list + pid_hashfn(pid), *le = list;
        while ((le = list_next(le)) != list)
        {
            struct proc_struct *proc = le2proc(le, hash_link);
            if (proc->pid == pid)
            {
                return proc;
            }
        }
    }
    return NULL;
}


int
kernel_thread(int (*fn)(void *), void *arg, uint32_t clone_flags)
{
    struct trapframe tf;
    memset(&tf, 0, sizeof(tf));
    tf.gpr.s0 = (uintptr_t)fn;
    tf.gpr.s1 = (uintptr_t)arg;
    tf.status = (read_csr(sstatus) | SSTATUS_SPP | SSTATUS_SPIE)
                & ~SSTATUS_SIE;
    tf.epc = (uintptr_t)kernel_thread_entry;
    return do_fork(clone_flags | CLONE_VM, 0, &tf);
}

// setup_kstack - alloc pages with size KSTACKPAGE as process kernel stack
static int
setup_kstack(struct proc_struct *proc)
{
    struct Page *page = alloc_pages(KSTACKPAGE);
    if (page != NULL)
    {
        proc->kstack = (uintptr_t)page2kva(page);
        return 0;
    }
    return -E_NO_MEM;
}

// put_kstack - free the memory space of process kernel stack
static void
put_kstack(struct proc_struct *proc)
{
    free_pages(kva2page((void *)(proc->kstack)), KSTACKPAGE);
}

// setup_pgdir - alloc one page as PDT
static int
setup_pgdir(struct mm_struct *mm)
{
    struct Page *page;
    if ((page = alloc_page()) == NULL)
    {
        return -E_NO_MEM;
    }
    pde_t *pgdir = page2kva(page);
    memcpy(pgdir, boot_pgdir_va, PGSIZE);

    mm->pgdir = pgdir;
    return 0;
}

// put_pgdir - free the memory space of PDT
static void
put_pgdir(struct mm_struct *mm)
{
    free_page(kva2page(mm->pgdir));
}



//lab5 function3 2413467
static int copy_mm(uint32_t clone_flags, struct proc_struct *proc)
{
    struct mm_struct *oldmm = current->mm, *mm;
    int ret = -E_NO_MEM;
    if (oldmm == NULL) return 0;
    if (clone_flags & CLONE_VM) {
        mm = oldmm;
    } else {
        if ((mm = mm_create()) == NULL) return ret;
        if ((ret = setup_pgdir(mm)) != 0) goto bad_mm;
        lock_mm(oldmm);
        ret = dup_mmap(mm, oldmm);
        unlock_mm(oldmm);
        if (ret != 0) {
            exit_mmap(mm);
            put_pgdir(mm);
            goto bad_mm;
        }
    }
    mm_count_inc(mm);
    proc->mm = mm;
    proc->pgdir = PADDR(mm->pgdir);
    return 0;
bad_mm:
    mm_destroy(mm);
    return ret;
}




//lab5 function2 2413533
static void
release_current_mm(void)
{
    struct mm_struct *mm = current->mm;
    if (mm == NULL) {
        return;
    }

    current->mm = NULL;
    current->pgdir = boot_pgdir_pa;
    write_csr(satp, ((uintptr_t)SATP_MODE_SV39 << 60) |
                    (boot_pgdir_pa >> RISCV_PGSHIFT));
    flush_tlb();

    if (mm_count_dec(mm) == 0) {
        exit_mmap(mm);
        put_pgdir(mm);
        mm_destroy(mm);
    }
}

static bool
exec_source_ok(struct mm_struct *mm, const void *ptr, size_t len)
{
    uintptr_t start = (uintptr_t)ptr;
    if (!user_mem_check(mm, start, len, 0)) {
        return 0;
    }
    if (mm != NULL) {
        for (uintptr_t va = ROUNDDOWN(start, PGSIZE);
             va < start + len; va += PGSIZE) {
            pte_t *pte = get_pte(mm->pgdir, va, 0);
            if (pte == NULL ||
                (*pte & (PTE_V | PTE_U | PTE_R)) !=
                (PTE_V | PTE_U | PTE_R)) {
                return 0;
            }
        }
    }
    return 1;
}

static int
load_icode(unsigned char *binary, size_t size)
{
    if (size < sizeof(struct elfhdr)) {
        return -E_INVAL_ELF;
    }
    struct elfhdr *elf = (struct elfhdr *)binary;
    if (elf->e_magic != ELF_MAGIC ||
        elf->e_phentsize != sizeof(struct proghdr) ||
        elf->e_phoff > size ||
        elf->e_phnum > (size - elf->e_phoff) / sizeof(struct proghdr)) {
        return -E_INVAL_ELF;
    }

    struct mm_struct *mm = mm_create();
    if (mm == NULL) {
        return -E_NO_MEM;
    }
    int ret = setup_pgdir(mm);
    if (ret != 0) {
        mm_destroy(mm);
        return ret;
    }

    struct proghdr *ph = (struct proghdr *)(binary + elf->e_phoff);
    for (int i = 0; i < elf->e_phnum; i++, ph++) {
        if (ph->p_type != ELF_PT_LOAD) {
            continue;
        }

        ret = -E_INVAL_ELF;
        if (ph->p_filesz > ph->p_memsz ||
            ph->p_offset > size ||
            ph->p_filesz > size - ph->p_offset) {
            goto failed;
        }
        if (ph->p_memsz == 0) {
            continue;
        }
        uintptr_t va = ph->p_va;
        if (va < USERBASE || va >= USTACKTOP - USTACKSIZE ||
            ph->p_memsz > USTACKTOP - USTACKSIZE - va) {
            goto failed;
        }

        uintptr_t begin = ROUNDDOWN(va, PGSIZE);
        uintptr_t end = ROUNDUP(va + ph->p_memsz, PGSIZE);
        uintptr_t file_end = va + ph->p_filesz;
        uint32_t vm_flags = 0, perm = PTE_U;

        if (ph->p_flags & ELF_PF_R) {
            vm_flags |= VM_READ;
            perm |= PTE_R;
        }
        if (ph->p_flags & ELF_PF_W) {
            vm_flags |= VM_READ | VM_WRITE;
            perm |= PTE_R | PTE_W;
        }
        if (ph->p_flags & ELF_PF_X) {
            vm_flags |= VM_EXEC;
            perm |= PTE_X;
        }
        if (vm_flags == 0) {
            goto failed;
        }

        list_entry_t *head = &mm->mmap_list;
        for (list_entry_t *le = list_next(head);
             le != head; le = list_next(le)) {
            struct vma_struct *vma = le2vma(le, list_link);
            if (begin < vma->vm_end && end > vma->vm_start) {
                goto failed;
            }
        }

        ret = mm_map(mm, begin, end - begin, vm_flags, NULL);
        if (ret != 0) {
            goto failed;
        }

        ret = -E_NO_MEM;
        for (uintptr_t la = begin; la < end; la += PGSIZE) {
            struct Page *page = pgdir_alloc_page(mm->pgdir, la, perm);
            if (page == NULL) {
                goto failed;
            }
            unsigned char *dst = page2kva(page);
            memset(dst, 0, PGSIZE);

            uintptr_t from = la < va ? va : la;
            uintptr_t to = la + PGSIZE < file_end
                         ? la + PGSIZE : file_end;
            if (from < to) {
                memcpy(dst + from - la,
                       binary + ph->p_offset + from - va,
                       to - from);
            }
        }
    }

    ret = -E_INVAL_ELF;
    if (elf->e_entry < USERBASE || elf->e_entry >= USTACKTOP - USTACKSIZE) {
        goto failed;
    }
    pte_t *entry = get_pte(mm->pgdir, elf->e_entry, 0);
    if (entry == NULL ||
        (*entry & (PTE_V | PTE_U | PTE_X)) !=
        (PTE_V | PTE_U | PTE_X)) {
        goto failed;
    }

    ret = mm_map(mm, USTACKTOP - USTACKSIZE, USTACKSIZE,
                 VM_READ | VM_WRITE | VM_STACK, NULL);
    if (ret != 0) {
        goto failed;
    }
    ret = -E_NO_MEM;
    for (uintptr_t va = USTACKTOP - USTACKSIZE + PGSIZE;
         va < USTACKTOP; va += PGSIZE) {
        struct Page *page = pgdir_alloc_page(
            mm->pgdir, va, PTE_U | PTE_R | PTE_W);
        if (page == NULL) {
            goto failed;
        }
        memset(page2kva(page), 0, PGSIZE);
    }

    mm_count_inc(mm);
    current->mm = mm;
    current->pgdir = PADDR(mm->pgdir);
    write_csr(satp, ((uintptr_t)SATP_MODE_SV39 << 60) |
                    (current->pgdir >> RISCV_PGSHIFT));
    flush_tlb();
    // fence.i：同步指令缓存，兼容当前汇编器
    asm volatile(".word 0x0000100f" ::: "memory");

    struct trapframe *tf = current->tf;
    memset(tf, 0, sizeof(*tf));
    tf->gpr.sp = USTACKTOP;
    tf->epc = elf->e_entry;
    tf->status = (read_csr(sstatus) | SSTATUS_SPIE | SSTATUS_SUM)
                 & ~(SSTATUS_SPP | SSTATUS_SIE);
    return 0;

failed:
    exit_mmap(mm);
    put_pgdir(mm);
    mm_destroy(mm);
    return ret;
}

int
do_execve(const char *name, size_t len,
          unsigned char *binary, size_t size)
{
    struct mm_struct *mm = current->mm;
    char local_name[PROC_NAME_LEN + 1];
    memset(local_name, 0, sizeof(local_name));

    if (len > PROC_NAME_LEN) {
        len = PROC_NAME_LEN;
    }
    if (current->tf == NULL || size < sizeof(struct elfhdr) ||
        size > KMEMSIZE ||
        (len != 0 && !exec_source_ok(mm, name, len)) ||
        !exec_source_ok(mm, binary, size)) {
        return -E_INVAL;
    }
    if (len != 0) {
        memcpy(local_name, name, len);
    }

    struct Page *image_pages = NULL;
    size_t npage = 0;
    unsigned char *image = binary;
    if (mm != NULL) {
        npage = ROUNDUP(size, PGSIZE) / PGSIZE;
        image_pages = alloc_pages(npage);
        if (image_pages == NULL) {
            return -E_NO_MEM;
        }
        image = page2kva(image_pages);
        memcpy(image, binary, size);
    }

    release_current_mm();
    int ret = load_icode(image, size);
    if (image_pages != NULL) {
        free_pages(image_pages, npage);
    }
    if (ret != 0) {
        do_exit(ret);
        panic("do_exit returned after exec failure");
    }
    set_proc_name(current, local_name);
    return 0;
}

//lab5 function3 2413467
static void
copy_thread(struct proc_struct *proc, uintptr_t esp, struct trapframe *tf)
{
    proc->tf = (struct trapframe *)(proc->kstack + KSTACKSIZE
                                  - sizeof(struct trapframe));
    *proc->tf = *tf;
    proc->tf->gpr.a0 = 0;
    proc->tf->gpr.sp = esp ? esp : proc->kstack + KSTACKSIZE;
    proc->context.ra = (uintptr_t)forkret;
    proc->context.sp = (uintptr_t)proc->tf;
}
int
do_fork(uint32_t clone_flags, uintptr_t stack, struct trapframe *tf)
{
    int ret = -E_NO_FREE_PROC;
    struct proc_struct *proc;
    if (nr_process >= MAX_PROCESS) {
        return ret;
    }
    ret = -E_NO_MEM;
    if ((proc = alloc_proc()) == NULL) {
        return ret;
    }
    proc->parent = current;
    if (setup_kstack(proc) != 0) {
        goto bad_proc;
    }
    if ((ret = copy_mm(clone_flags, proc)) != 0) {
        goto bad_kstack;
    }
    copy_thread(proc, stack, tf);

    bool intr_flag;
    local_intr_save(intr_flag);
    proc->pid = get_pid();
    hash_proc(proc);
    set_links(proc);
    wakeup_proc(proc);
    local_intr_restore(intr_flag);
    return proc->pid;

bad_kstack:
    put_kstack(proc);
bad_proc:
    kfree(proc);
    return ret;
}


//lab5 function4 2413533
int
do_exit(int error_code)
{
    if (current == idleproc || current == initproc) {
        panic("idleproc or initproc cannot exit");
    }

    release_current_mm();

    bool intr_flag;
    local_intr_save(intr_flag);

    current->state = PROC_ZOMBIE;
    current->exit_code = error_code;

    struct proc_struct *parent = current->parent;
    if (parent != NULL &&
        parent->state == PROC_SLEEPING &&
        parent->wait_state == WT_CHILD) {
        wakeup_proc(parent);
    }

    while (current->cptr != NULL) {
        struct proc_struct *child = current->cptr;
        current->cptr = child->optr;

        if (current->cptr != NULL) {
            current->cptr->yptr = NULL;
        }

        child->parent = initproc;
        child->yptr = NULL;
        child->optr = initproc->cptr;

        if (initproc->cptr != NULL) {
            initproc->cptr->yptr = child;
        }
        initproc->cptr = child;

        if (child->state == PROC_ZOMBIE &&
            initproc->state == PROC_SLEEPING &&
            initproc->wait_state == WT_CHILD) {
            wakeup_proc(initproc);
        }
    }

    local_intr_restore(intr_flag);
    schedule();

    panic("do_exit returned");
}

int
do_wait(int pid, int *code_store)
{
    if (pid < 0) {
        return -E_BAD_PROC;
    }
    if (code_store != NULL &&
        !user_mem_check(current->mm, (uintptr_t)code_store,
                        sizeof(int), 1)) {
        return -E_INVAL;
    }

    while (1) {
        if (current->flags & PF_EXITING) {
            do_exit(-E_KILLED);
        }

        bool intr_flag;
        local_intr_save(intr_flag);

        bool has_child = 0;
        struct proc_struct *proc = current->cptr;

        while (proc != NULL) {
            if (pid == 0 || proc->pid == pid) {
                has_child = 1;

                if (proc->state == PROC_ZOMBIE) {
                    break;
                }
            }
            proc = proc->optr;
        }

        if (proc != NULL) {
            if (code_store != NULL &&
                !copy_to_user(current->mm, code_store,
                              &proc->exit_code, sizeof(int))) {
                local_intr_restore(intr_flag);
                return -E_INVAL;
            }

            unhash_proc(proc);
            remove_links(proc);

            local_intr_restore(intr_flag);

            put_kstack(proc);
            kfree(proc);
            return 0;
        }

        if (!has_child) {
            local_intr_restore(intr_flag);
            return -E_BAD_PROC;
        }

        current->state = PROC_SLEEPING;
        current->wait_state = WT_CHILD;
        schedule();

        current->wait_state = 0;
        local_intr_restore(intr_flag);
    }
}

int
do_yield(void)
{
    current->need_resched = 1;
    return 0;
}

int
do_kill(int pid)
{
    bool intr_flag;
    local_intr_save(intr_flag);

    struct proc_struct *proc = find_proc(pid);

    if (proc == NULL || proc == idleproc ||
        proc == initproc || proc->state == PROC_ZOMBIE ||
        (proc->flags & PF_EXITING)) {
        local_intr_restore(intr_flag);
        return -E_INVAL;
    }

    proc->flags |= PF_EXITING;

    if (proc->state == PROC_SLEEPING &&
        (proc->wait_state & WT_INTERRUPTED)) {
        wakeup_proc(proc);
    }

    local_intr_restore(intr_flag);
    return 0;
}

#define __KERNEL_EXECVE(name, binary, size) ({           \
    cprintf("kernel_execve: pid = %d, name = \"%s\".\n", \
            current->pid, name);                         \
    kernel_execve(name, binary, (size_t)(size));         \
})

#define KERNEL_EXECVE(x) ({                                    \
    extern unsigned char _binary_obj___user_##x##_out_start[], \
        _binary_obj___user_##x##_out_size[];                   \
    __KERNEL_EXECVE(#x, _binary_obj___user_##x##_out_start,    \
                    _binary_obj___user_##x##_out_size);        \
})

#define __KERNEL_EXECVE2(x, xstart, xsize) ({   \
    extern unsigned char xstart[], xsize[];     \
    __KERNEL_EXECVE(#x, xstart, (size_t)xsize); \
})

#define KERNEL_EXECVE2(x, xstart, xsize) __KERNEL_EXECVE2(x, xstart, xsize)


static int
kernel_execve(const char *name, unsigned char *binary, size_t size)
{
    bool intr_flag;
    local_intr_save(intr_flag);

    struct trapframe tf;
    struct trapframe *old_tf = current->tf;

    memset(&tf, 0, sizeof(tf));
    current->tf = &tf;

    int ret = do_execve(name, strlen(name), binary, size);

    if (ret != 0) {
        current->tf = old_tf;
        local_intr_restore(intr_flag);
        return ret;
    }

    struct trapframe *new_tf =
        (struct trapframe *)(current->kstack + KSTACKSIZE
                            - sizeof(struct trapframe));

    current->tf = new_tf;
    forkrets(memmove(new_tf, &tf, sizeof(tf)));

    panic("kernel_execve returned unexpectedly");
}

static int
user_main(void *arg)
{
#ifdef TEST
    int ret = KERNEL_EXECVE2(TEST, TESTSTART, TESTSIZE);
#else
    int ret = KERNEL_EXECVE(exit);
#endif
    panic("kernel_execve failed: %e", ret);
    return ret;
}

static int
init_main(void *arg)
{
    size_t free_before = nr_free_pages();
    size_t allocated_before = kallocated();

    int pid = kernel_thread(user_main, NULL, 0);

    if (pid <= 0) {
        panic("create user_main failed");
    }

    while (do_wait(0, NULL) == 0) {
        schedule();
    }

    cprintf("all user-mode processes have quit.\n");

    assert(current == initproc);
    assert(current->cptr == NULL);
    assert(nr_process == 2);
    assert(list_next(&proc_list) == &initproc->list_link);
    assert(list_prev(&proc_list) == &initproc->list_link);

    if (nr_free_pages() == free_before &&
        kallocated() == allocated_before) {
        cprintf("init check memory pass.\n");
    } else {
        cprintf("init check memory failed: free pages %d -> %d\n",
                (int)free_before, (int)nr_free_pages());
    }

    while (1) {
        schedule();
    }
}

void
proc_init(void)
{
    list_init(&proc_list);

    for (int i = 0; i < HASH_LIST_SIZE; i++) {
        list_init(&hash_list[i]);
    }

    idleproc = alloc_proc();
    if (idleproc == NULL) {
        panic("alloc idleproc failed");
    }

    idleproc->pid = 0;
    idleproc->state = PROC_RUNNABLE;
    idleproc->kstack = (uintptr_t)bootstack;
    idleproc->need_resched = 1;

    char idle_name[PROC_NAME_LEN + 1] = "idle";
    set_proc_name(idleproc, idle_name);

    nr_process++;
    current = idleproc;

    int pid = kernel_thread(init_main, NULL, 0);

    if (pid <= 0) {
        panic("create initproc failed");
    }

    initproc = find_proc(pid);
    assert(initproc != NULL);

    char init_name[PROC_NAME_LEN + 1] = "init";
    set_proc_name(initproc, init_name);

    assert(idleproc->pid == 0);
    assert(initproc->pid == 1);
}

// For lab6, set the process's priority (bigger value will get more CPU time)
void lab6_set_priority(uint32_t priority)
{
    cprintf("set priority to %d\n", priority);
    if (priority == 0)
        current->lab6_priority = 1;
    else
        current->lab6_priority = priority;
}
