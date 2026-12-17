#ifndef CPU_USAGE_H
#define CPU_USAGE_H

typedef struct {
    double usage_percent;
} CPUUsage;

int get_cpu_usage(CPUUsage *usage);

#endif
