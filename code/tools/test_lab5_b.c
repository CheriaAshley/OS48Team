// Included only by tools/check_lab5_b.py in an isolated test tree.
#include <sbi.h>

static const struct pmm_manager *real_manager;
static int fail_after;
static struct Page *test_alloc(size_t n)
{
    if (fail_after == 0) return NULL;
    if (fail_after > 0) fail_after--;
    return real_manager->alloc_pages(n);
}

static struct mm_struct *test_mm(void)
{
    struct mm_struct *mm = mm_create();
    assert(mm && setup_pgdir(mm) == 0);
    assert(mm_map(mm, UTEXT, 3 * PGSIZE, VM_READ | VM_WRITE, NULL) == 0);
    return mm;
}

static void destroy_test_mm(struct mm_struct *mm)
{
    assert(mm_count(mm) == 0);
    exit_mmap(mm);
    put_pgdir(mm);
    mm_destroy(mm);
}

static void activate_test_mm(struct mm_struct *mm)
{
    current->mm = mm;
    write_csr(satp, ((uintptr_t)SATP_MODE_SV39 << 60) | (PADDR(mm->pgdir) >> 12));
    flush_tlb();
    set_csr(sstatus, SSTATUS_SUM);
}

void proc_init(void)
{
    list_init(&proc_list);
    for (int i = 0; i < HASH_LIST_SIZE; i++) list_init(&hash_list[i]);
    current = idleproc = alloc_proc();
    assert(current);
    current->pid = 0;
    current->kstack = (uintptr_t)bootstack;
    current->state = PROC_RUNNABLE;
    nr_process = 1;
    size_t initial = nr_free_pages();
    struct mm_struct *parent = test_mm(), *child = test_mm(), *third = test_mm();
    struct Page *page = pgdir_alloc_page(parent->pgdir, UTEXT, PTE_U | PTE_R | PTE_W);
    assert(page);
    memset(page2kva(page), 0x35, PGSIZE);
    assert(copy_range(child->pgdir, parent->pgdir, UTEXT, UTEXT + PGSIZE, 0) == 0);
    struct Page *eager = get_page(child->pgdir, UTEXT, NULL);
    assert(eager != page && memcmp(page2kva(page), page2kva(eager), PGSIZE) == 0);
    ((char *)page2kva(eager))[0] = 0x41;
    assert(((char *)page2kva(page))[0] == 0x35);
    page_remove(child->pgdir, UTEXT);
    cprintf("[B eager copy isolation] PASS\n");
    assert(copy_range(child->pgdir, parent->pgdir, UTEXT, UTEXT + PGSIZE, 1) == 0);
    assert(copy_range(third->pgdir, parent->pgdir, UTEXT, UTEXT + PGSIZE, 1) == 0);
    assert(page_ref(page) == 3 && get_page(child->pgdir, UTEXT, NULL) == page);
    assert(!(*get_pte(parent->pgdir, UTEXT, 0) & PTE_W));
    assert(*get_pte(child->pgdir, UTEXT, 0) & PTE_COW);
    cprintf("[B COW repeated sharing] PASS\n");
    // Model an unsafe kernel write through a direct-map alias, then restore data.
    // This demonstrates the bypass class, not the Linux CVE's racing syscalls.
    ((volatile unsigned char *)page2kva(get_page(child->pgdir, UTEXT, NULL)))[0] = 0xEE;
    assert(((volatile unsigned char *)page2kva(get_page(parent->pgdir, UTEXT, NULL)))[0] == 0xEE);
    ((unsigned char *)page2kva(page))[0] = 0x35;
    cprintf("[B unsafe direct-map write model reproduced] PASS\n");
    struct pmm_manager injected = *pmm_manager;
    real_manager = pmm_manager;
    injected.alloc_pages = test_alloc;
    pmm_manager = &injected;
    fail_after = 0;
    assert(cow_resolve(child, UTEXT) == -E_NO_MEM);
    assert(get_page(child->pgdir, UTEXT, NULL) == page && page_ref(page) == 3);
    assert(!(*get_pte(child->pgdir, UTEXT, 0) & PTE_W));
    pmm_manager = real_manager;
    cprintf("[B COW allocation failure preserves mapping] PASS\n");
    activate_test_mm(child);
    *(volatile unsigned char *)UTEXT = 0x72; // Real MMU write fault, repaired by trap.c.
    assert(*(volatile unsigned char *)UTEXT == 0x72);
    assert(((unsigned char *)page2kva(page))[0] == 0x35 && page_ref(page) == 2);
    assert(get_page(child->pgdir, UTEXT, NULL) != page);
    cprintf("[B COW hardware store fault and retry] PASS\n");
    activate_test_mm(third);
    unsigned char value = 0x64;
    assert(copy_to_user(third, (void *)UTEXT, &value, 1));
    assert(*(volatile unsigned char *)UTEXT == value && page_ref(page) == 1);
    assert(((unsigned char *)page2kva(page))[0] == 0x35);
    cprintf("[B kernel copy_to_user COW] PASS\n");
    size_t before = nr_free_pages();
    assert(cow_resolve(parent, UTEXT) == 0);
    assert(nr_free_pages() == before && get_page(parent->pgdir, UTEXT, NULL) == page);
    assert((*get_pte(parent->pgdir, UTEXT, 0) & (PTE_W | PTE_COW)) == PTE_W);
    // Genuine read-only mappings must never gain write permission.
    assert(page_insert(parent->pgdir, page, UTEXT + PGSIZE, PTE_U | PTE_R) == 0);
    assert(copy_range(child->pgdir, parent->pgdir, UTEXT+PGSIZE, UTEXT+2*PGSIZE, 1) == 0);
    assert(!(*get_pte(child->pgdir, UTEXT+PGSIZE, 0) & PTE_COW));
    assert(cow_resolve(child, UTEXT+PGSIZE) == -E_INVAL);
    assert(!copy_to_user(child, (void *)(UTEXT+PGSIZE), &value, 1));
    assert(cow_resolve(child, USERBASE - PGSIZE) == -E_INVAL);
    assert(!user_mem_check(child, (uintptr_t)-4, 8, 1));
    cprintf("[B last reference, read-only protection, invalid address] PASS\n");
    activate_test_mm(parent);
    // Exercise actual do_fork, copy_mm and dup_mmap, including parent links.
    struct trapframe tf;
    memset(&tf, 0, sizeof(tf));
    set_mm_count(parent, 1);
    // Inject page-allocation failures at each partial-fork stage.
    for (int limit = 0; limit < 4; limit++) {
        size_t available = nr_free_pages();
        fail_after = limit;
        pmm_manager = &injected;
        int failed_pid = do_fork(0, USTACKTOP, &tf);
        pmm_manager = real_manager;
        cprintf("failure stage %d: free pages %d -> %d\n", limit, available, nr_free_pages());
        assert(failed_pid == -E_NO_MEM);
        assert(nr_process == 1 && current->cptr == NULL);
        assert(nr_free_pages() == available);
    }
    cprintf("[B partial fork allocation failure cleanup] PASS\n");
    int pid = do_fork(0, USTACKTOP, &tf);
    struct proc_struct *proc = find_proc(pid);
    assert(pid > 0 && proc && proc->parent == current && current->cptr == proc);
    assert(proc->tf->gpr.a0 == 0 && proc->tf->gpr.sp == USTACKTOP);
    assert(proc->mm != parent && proc->mm->map_count == parent->map_count);
    assert(get_page(proc->mm->pgdir, UTEXT, NULL) == page);
    assert(proc->state == PROC_RUNNABLE);
    set_mm_count(proc->mm, 0);
    destroy_test_mm(proc->mm);
    unhash_proc(proc); remove_links(proc); put_kstack(proc); kfree(proc);
    pid = do_fork(CLONE_VM, USTACKTOP, &tf);
    proc = find_proc(pid);
    assert(proc->mm == parent && mm_count(parent) == 2);
    mm_count_dec(parent);
    unhash_proc(proc); remove_links(proc); put_kstack(proc); kfree(proc);
    set_mm_count(parent, 0);
    cprintf("[B fork returns, process tree, dup_mmap, CLONE_VM] PASS\n");
    write_csr(satp, ((uintptr_t)SATP_MODE_SV39 << 60) | (boot_pgdir_pa >> 12));
    flush_tlb(); current->mm = NULL;
    destroy_test_mm(third); destroy_test_mm(child); destroy_test_mm(parent);
    assert(nr_free_pages() == initial);
    cprintf("[B mapping and process resource reclamation] PASS\n");
    cprintf("[B ALL COMPONENT TESTS] PASS\n");
    sbi_shutdown();
    while (1);
}

// C-owned entry points are fail-fast boundaries in this component harness.
int do_exit(int code) { panic("C do_exit reached: %d", code); }
int do_wait(int pid, int *code) { panic("C do_wait reached"); }
int do_execve(const char *name, size_t len, unsigned char *binary, size_t size) { panic("C exec reached"); }
int do_yield(void) { panic("C yield reached"); }
int do_kill(int pid) { panic("C kill reached"); }
