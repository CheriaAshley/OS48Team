#include <defs.h>
#include <list.h>
#include <proc.h>
#include <assert.h>
#include <sched.h>

// Lab6 Challenge 1: SJF Scheduler

static void
SJF_init(struct run_queue *rq)
{
    list_init(&rq->run_list);
    rq->lab6_run_pool = NULL;
    rq->proc_num = 0;
}

static void
SJF_enqueue(struct run_queue *rq, struct proc_struct *proc)
{
    assert(proc->rq == NULL);
    assert(list_empty(&proc->run_link));

    if (proc->sjf_run_ticks > 0)
    {
        if (proc->sjf_estimate == 0)
        {
            proc->sjf_estimate = proc->sjf_run_ticks;
        }
        else
        {
            proc->sjf_estimate =
                ((uint64_t)proc->sjf_estimate +
                 proc->sjf_run_ticks) / 2;
        }

        proc->sjf_run_ticks = 0;
    }

    list_add_before(&rq->run_list, &proc->run_link);
    proc->rq = rq;
    rq->proc_num++;
}

static void
SJF_dequeue(struct run_queue *rq, struct proc_struct *proc)
{
    assert(proc->rq == rq);
    assert(!list_empty(&proc->run_link));
    assert(rq->proc_num > 0);

    list_del_init(&proc->run_link);
    proc->rq = NULL;
    rq->proc_num--;
}

static struct proc_struct *
SJF_pick_next(struct run_queue *rq)
{
    struct proc_struct *best = NULL;
    list_entry_t *head = &rq->run_list;

    for (list_entry_t *le = list_next(head);
         le != head;
         le = list_next(le))
    {
        struct proc_struct *proc = le2proc(le, run_link);

        if (best == NULL ||
            proc->sjf_estimate < best->sjf_estimate)
        {
            best = proc;
        }
    }

    return best;
}

static void
SJF_proc_tick(struct run_queue *rq, struct proc_struct *proc)
{
    (void)rq;

    if (proc->sjf_run_ticks < (uint32_t)-1)
        proc->sjf_run_ticks++;
}

struct sched_class sjf_sched_class = {
    .name = "SJF_scheduler",
    .init = SJF_init,
    .enqueue = SJF_enqueue,
    .dequeue = SJF_dequeue,
    .pick_next = SJF_pick_next,
    .proc_tick = SJF_proc_tick,
};