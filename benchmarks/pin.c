#define _GNU_SOURCE
#include <sched.h>
#include <stdio.h>
#include <unistd.h>

static int pin(void)
{
    cpu_set_t allowed;
    if (sched_getaffinity(0, sizeof allowed, &allowed) < 0) return -1;
    for (int cpu = 0; cpu < CPU_SETSIZE; cpu++) {
        if (!CPU_ISSET(cpu, &allowed)) continue;
        CPU_ZERO(&allowed);
        CPU_SET(cpu, &allowed);
        if (sched_setaffinity(0, sizeof allowed, &allowed) < 0) return -1;
        printf("Using logical CPU %d\n", cpu);
        fflush(stdout);
        return 0;
    }
    return -1;
}

int main(int argc, char **argv)
{
    if (argc < 2) return 2;
    if (pin() < 0) perror("Running without CPU pinning");
    execv(argv[1], argv + 1);
    perror(argv[1]);
    return 1;
}
