#ifndef CPU_USAGE_H
#define CPU_USAGE_H

#define MAX_LOGICAL_CPUS 256

typedef struct {
    double total_usage;
    double cpu_usage[MAX_LOGICAL_CPUS];
    unsigned int cpu_count;
} CPUUsage;

int get_cpu_usage(CPUUsage *usage);

#endif
