#ifndef CPU_USAGE_H
#define CPU_USAGE_H

#include <stdint.h>

#define MAX_LOGICAL_CPUS 256

typedef struct {
    double total_usage;
    double cpu_usage[MAX_LOGICAL_CPUS];
    unsigned int cpu_count;
} CPUUsage;

typedef struct {
    uint64_t total;
    uint64_t idle;
} CPUStats;

typedef struct {
    CPUStats total;
    CPUStats logical[MAX_LOGICAL_CPUS];
    unsigned int count;
} CPUData;

/* Keeps the previous reading between calls. Initialize it with
   cpu_monitor_init(). */
typedef struct {
    CPUData prev;
    int has_prev;
} CPUMonitor;

void cpu_monitor_init(CPUMonitor *monitor);

/* Reads /proc/stat and computes the usage since the previous call.
   The first call only stores the reading and reports 0%.
   It never blocks: the caller waits between calls. */
int cpu_monitor_update(CPUMonitor *monitor, CPUUsage *usage);

#endif
