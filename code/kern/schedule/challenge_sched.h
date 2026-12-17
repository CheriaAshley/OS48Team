#ifndef __CHALLENGE_SCHED_H__
#define __CHALLENGE_SCHED_H__

#include <sched.h>

extern struct sched_class fifo_sched_class;
extern struct sched_class sjf_sched_class;
extern struct sched_class cfs_sched_class;

#endif