#ifndef RLB_BENCH_BATCH_H
#define RLB_BENCH_BATCH_H

#include <stdint.h>
#include <stdbool.h>

enum { SWEEP = 256, WARMUP_BATCHES = 16, MEASURED_BATCHES = 96 };

void bench_hidden(void);
void bench_begin(void);
uint64_t bench_flush(bool validate);
void bench_end(void);

#endif
