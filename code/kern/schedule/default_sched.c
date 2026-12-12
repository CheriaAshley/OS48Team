
#include <defs.h>
#include <list.h>
#include <proc.h>
#include <assert.h>
#include <default_sched.h>

//lab6 function2 2413195

// 初始化运行队列
static void
RR_init(struct run_queue *rq)
{
    list_init(&(rq->run_list));//建立空链表
    rq->proc_num = 0;
    rq->max_time_slice = MAX_TIME_SLICE;
}

// 将进程加入运行队列尾部
static void
RR_enqueue(struct run_queue *rq,
           struct proc_struct *proc)
{
    assert(list_empty(&(proc->run_link)));//防止重复入队,判断该节点的 next 是否指向自己。

    list_add_before(&(rq->run_list),
                    &(proc->run_link));

    if (proc->time_slice <= 0 ||
        proc->time_slice > rq->max_time_slice)
    {
        proc->time_slice = rq->max_time_slice;
    }

    proc->rq = rq;
    rq->proc_num++;
}

// 将指定进程移出运行队列
static void
RR_dequeue(struct run_queue *rq,
           struct proc_struct *proc)
{
    assert(!list_empty(&(proc->run_link)));
    assert(proc->rq == rq);

    //不仅从链表中删除节点，还会重新初始化这个节点，让它的 prev 和 next 都指向自身
    list_del_init(&(proc->run_link));

    proc->rq = NULL;
    rq->proc_num--;
}

// 选择运行队列的队首进程
static struct proc_struct *
RR_pick_next(struct run_queue *rq)
{
    list_entry_t *le = list_next(&(rq->run_list));//通过队列头找到第一个链表节点。

    if (le != &(rq->run_list))//判断队列是否为空
    {
        return le2proc(le, run_link);//可以根据结构体内部成员的地址，反推出整个结构体的起始地址。
    }

    return NULL;
}

// 消耗时间片并设置重新调度标志
static void
RR_proc_tick(struct run_queue *rq,
             struct proc_struct *proc)
{
    if (proc->time_slice > 0)
    {
        proc->time_slice--;
    }

    if (proc->time_slice == 0)
    {
        proc->need_resched = 1;
    }
}

// 将 RR 的具体实现绑定到统一调度接口
struct sched_class default_sched_class =
{
    .name = "RR_scheduler",
    .init = RR_init,
    .enqueue = RR_enqueue,
    .dequeue = RR_dequeue,
    .pick_next = RR_pick_next,
    .proc_tick = RR_proc_tick,
};
