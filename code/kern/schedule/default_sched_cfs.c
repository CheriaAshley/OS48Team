#include <defs.h>
#include <list.h>
#include <proc.h>
#include <sched.h>
#include <assert.h>

#define CFS_SCALE (1ULL << 20)

static uint64_t min_vruntime;

static void
CFS_init(struct run_queue *rq)
{
    list_init(&(rq->run_list));
    rq->lab6_run_pool = NULL;
    rq->proc_num = 0;
    min_vruntime = 0;
}

static void
CFS_enqueue(struct run_queue *rq, struct proc_struct *proc)
{
    assert(list_empty(&(proc->run_link)));

    if (proc->cfs_vruntime < min_vruntime)
    {
        proc->cfs_vruntime = min_vruntime;
    }

    list_add_before(&(rq->run_list), &(proc->run_link));

    if (proc->time_slice == 0 ||
        proc->time_slice > rq->max_time_slice)
    {
        proc->time_slice = rq->max_time_slice;
    }

    proc->rq = rq;
    rq->proc_num++;
}

static void
CFS_dequeue(struct run_queue *rq, struct proc_struct *proc)
{
    assert(!list_empty(&(proc->run_link)));
    assert(proc->rq == rq);

    list_del_init(&(proc->run_link));
    proc->rq = NULL;
    rq->proc_num--;
}

static struct proc_struct *
CFS_pick_next(struct run_queue *rq)
{
    list_entry_t *head = &(rq->run_list);
    list_entry_t *le = list_next(head);

    struct proc_struct *best = NULL;

    while (le != head)
    {
        struct proc_struct *proc =
            le2proc(le, run_link);

        if (best == NULL ||
            proc->cfs_vruntime < best->cfs_vruntime)
        {
            best = proc;
        }

        le = list_next(le);
    }

    return best;
}

static void
CFS_proc_tick(struct run_queue *rq, struct proc_struct *proc)
{
    uint64_t weight = proc->lab6_priority;

    if (weight == 0)
    {
        weight = 1;
    }

    uint64_t delta = CFS_SCALE / weight;

    if (delta == 0)
    {
        delta = 1;
    }

    proc->cfs_vruntime += delta;

    struct proc_struct *best = CFS_pick_next(rq);

    uint64_t candidate = proc->cfs_vruntime;

    if (best != NULL &&
        best->cfs_vruntime < candidate)
    {
        candidate = best->cfs_vruntime;
    }

    if (candidate > min_vruntime)
    {
        min_vruntime = candidate;
    }

    if (proc->time_slice > 0)
    {
        proc->time_slice--;
    }

    if (proc->time_slice == 0)
    {
        proc->need_resched = 1;
    }
}

struct sched_class cfs_sched_class = {
    .name = "CFS_scheduler",
    .init = CFS_init,
    .enqueue = CFS_enqueue,
    .dequeue = CFS_dequeue,
    .pick_next = CFS_pick_next,
    .proc_tick = CFS_proc_tick,
};