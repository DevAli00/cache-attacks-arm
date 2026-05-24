#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#include <stdlib.h>

#define BATCH      500
#define REPS       100          // accesses per batch
#define EVICT_SIZE (4 * 1024 * 1024)

uint8_t *evict_buf;
uint8_t target[64 * 1024];     // 64KB target region

static inline uint64_t get_ns() {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC_RAW, &t);
    return (uint64_t)t.tv_sec * 1000000000ULL + t.tv_nsec;
}

void full_evict() {
    volatile uint8_t sink = 0;
    for (int i = 0; i < EVICT_SIZE; i++)
        sink ^= evict_buf[i];
    (void)sink;
}

int main() {
    evict_buf = malloc(EVICT_SIZE);
    memset(evict_buf, 1, EVICT_SIZE);
    memset(target, 1, sizeof(target));

    uint64_t cold_total = 0, warm_total = 0;

    printf("=== Cache Oracle - Phase 1 ===\n\n");
    printf("%-20s %-20s\n", "COLD (ns/access)", "WARM (ns/access)");
    printf("%-20s %-20s\n", "----------------", "----------------");

    for (int i = 0; i < BATCH; i++) {
        volatile uint8_t sink = 0;

        // COLD: evict then measure REPS accesses to different cache lines
        full_evict();
        uint64_t t1 = get_ns();
        for (int r = 0; r < REPS; r++)
            sink ^= target[r * 64];   // one access per cache line
        uint64_t t2 = get_ns();
        (void)sink;

        // WARM: same accesses, all now cached
        uint64_t t3 = get_ns();
        for (int r = 0; r < REPS; r++)
            sink ^= target[r * 64];
        uint64_t t4 = get_ns();
        (void)sink;

        uint64_t cold = (t2 - t1) / REPS;
        uint64_t warm = (t4 - t3) / REPS;

        cold_total += cold;
        warm_total += warm;

        if (i < 20)
            printf("%-20llu %-20llu\n",
                   (unsigned long long)cold,
                   (unsigned long long)warm);
    }

    printf("\n=== Results over %d iterations ===\n", BATCH);
    printf("Average COLD: %llu ns/access\n", (unsigned long long)(cold_total / BATCH));
    printf("Average WARM: %llu ns/access\n", (unsigned long long)(warm_total / BATCH));
    printf("Ratio: %.1fx\n", (double)cold_total / warm_total);

    return 0;
}
