#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/syscall.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <linux/perf_event.h>

static long perf_event_open(struct perf_event_attr *hw_event,
                             pid_t pid, int cpu, int group_fd,
                             unsigned long flags) {
    return syscall(__NR_perf_event_open, hw_event, pid, cpu, group_fd, flags);
}

int main() {
    struct perf_event_attr pe;
    memset(&pe, 0, sizeof(pe));
    pe.type   = PERF_TYPE_HARDWARE;
    pe.size   = sizeof(pe);
    pe.config = PERF_COUNT_HW_CPU_CYCLES;
    pe.disabled = 0;

    int fd = perf_event_open(&pe, 0, -1, -1, 0);
    if (fd < 0) { perror("perf_event_open"); return 1; }

    struct perf_event_mmap_page *pc = mmap(NULL, 4096,
                                           PROT_READ, MAP_SHARED, fd, 0);
    if (pc == MAP_FAILED) { perror("mmap"); return 1; }

    printf("cap_user_rdpmc : %d\n", pc->cap_user_rdpmc);
    printf("index          : %d\n", pc->index);
    printf("offset         : %lld\n", pc->offset);

    return 0;
}
