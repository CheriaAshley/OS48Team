#include <stdio.h>
#include <ulib.h>

static volatile unsigned char data[8192] __attribute__((aligned(4096)));

int main(void)
{
    data[0] = 0x11;
    data[4096] = 0x22;
    for (int i = 0; i < 4; i++) {
        int pid = fork();
        assert(pid >= 0);
        if (pid == 0) {
            assert(data[0] == 0x11 && data[4096] == 0x22);
            data[0] = 0x40 + i;
            data[4096] = 0x50 + i;
            yield();
            assert(data[0] == 0x40 + i && data[4096] == 0x50 + i);
            exit(10 + i);
        }
        int code = -1;
        assert(waitpid(pid, &code) == 0 && code == 10 + i);
        assert(data[0] == 0x11 && data[4096] == 0x22);
    }
    cprintf("cowtest pass.\n");
    return 0;
}
