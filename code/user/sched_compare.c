#include <ulib.h>
#include <stdio.h>

#define N 3

static void
burn_ms(unsigned int duration)
{
    unsigned int start = gettime_msec();

    while (gettime_msec() - start < duration)
    {
        for (volatile int i = 0; i < 2000; i++)
        {
        }
    }
}

static void
run_case(const char *name, const unsigned int jobs[])
{
    int pids[N];
    unsigned int total_wait = 0;
    unsigned int total_turnaround = 0;

    cprintf("\n=== Case: %s ===\n", name);

    for (int i = 0; i < N; i++)
    {
        pids[i] = fork();
        assert(pids[i] >= 0);

        if (pids[i] == 0)
        {
            // Training phase
            burn_ms(jobs[i]);

            cprintf("Job %c trained: %u ms\n",
                    'A' + i, jobs[i]);

            // Measurement phase
            unsigned int ready = gettime_msec();

            yield();

            unsigned int start = gettime_msec();
            burn_ms(jobs[i]);
            unsigned int finish = gettime_msec();

            unsigned int waiting = start - ready;
            unsigned int turnaround = finish - ready;

            cprintf("Job %c finished: wait=%u ms, "
                    "turnaround=%u ms\n",
                    'A' + i, waiting, turnaround);

            assert(waiting < 65536);
            assert(turnaround < 65536);

            unsigned int result =
                (waiting << 16) | turnaround;

            exit((int)result);
        }
    }

    for (int i = 0; i < N; i++)
    {
        int status = 0;
        assert(waitpid(pids[i], &status) == 0);

        unsigned int result = (unsigned int)status;

        total_wait += result >> 16;
        total_turnaround += result & 0xFFFF;
    }

    cprintf("Average waiting time: %u ms\n",
            total_wait / N);

    cprintf("Average turnaround time: %u ms\n",
            total_turnaround / N);
}

int
main(void)
{
    const unsigned int mixed[N] = {300, 100, 200};
    const unsigned int equal[N] = {150, 150, 150};

    run_case("Mixed workload", mixed);
    run_case("Equal workload", equal);

    cprintf("\nsched_compare passed.\n");
    return 0;
}