#ifndef RLB_BENCH_MEASURE_H
#define RLB_BENCH_MEASURE_H

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

static uint64_t now_ns(void)
{
    struct timespec time;
    if (clock_gettime(CLOCK_MONOTONIC, &time) != 0) {
        perror("clock_gettime");
        exit(EXIT_FAILURE);
    }
    return (uint64_t)time.tv_sec * 1000000000 + time.tv_nsec;
}

static void measure(const char *name, uint64_t (*run)(uint64_t))
{
    const uint64_t warmup = 262144, calls = 4194304;
    uint64_t warm = run(warmup);
    uint64_t start = now_ns();
    uint64_t checksum = run(calls);
    uint64_t elapsed = now_ns() - start;
    printf("%s %" PRIu64 " %" PRIu64 " %" PRIu64 " %" PRIu64 " %" PRIu64 "\n",
           name, warmup, calls, warm, checksum, elapsed);
}

#endif
