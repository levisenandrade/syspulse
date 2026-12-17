#ifndef CPUINFO_H
#define CPUINFO_H

#define CPU_VENDOR_LENGTH 128
#define CPU_MODEL_LENGTH 256

typedef struct {
    char vendor[CPU_VENDOR_LENGTH];
    char model[CPU_MODEL_LENGTH];

    unsigned int logical_cpus;
    unsigned int physical_cores;
} CPUInfo;

int get_cpu_info(CPUInfo *cpu);

#endif
