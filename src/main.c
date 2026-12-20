#include <stdio.h>
#include <unistd.h>
#include "uptime.h"
#include "meminfo.h"
#include "cpuinfo.h"
#include "cpu_usage.h"

#define KIB_PER_GIB 1048576.0

int main(void) {
    UptimeInfo uptime;
    MemoryInfo memory;
    CPUInfo cpu;
    CPUUsage cpu_usage;
    CPUMonitor cpu_monitor;

    if (get_uptime(&uptime) != 0) {
        return 1;
    }

    if (get_memory(&memory) != 0) {
        return 1;
    }

    if (get_cpu_info(&cpu) != 0) {
        return 1;
    }

    /* A primeira leitura e so referencia; o uso vem da diferenca. */
    cpu_monitor_init(&cpu_monitor);

    if (cpu_monitor_update(&cpu_monitor, &cpu_usage) != 0) {
        return 1;
    }

    sleep(1);

    if (cpu_monitor_update(&cpu_monitor, &cpu_usage) != 0) {
        return 1;
    }

    printf("SysPulse v0.1.0\n\n");

    printf("SYSTEM\n");

    printf("  Uptime: %ldd %02dh %02dm %02ds\n",
           uptime.days,
           uptime.hours,
           uptime.minutes,
           uptime.seconds);

    printf("\nCPU\n");

    printf("  Vendor:         %s\n",
           cpu.vendor[0] != '\0' ? cpu.vendor : "Unknown");

    printf("  Model:          %s\n",
           cpu.model[0] != '\0' ? cpu.model : "Unknown");

    printf("  Logical CPUs:   %u\n",
           cpu.logical_cpus);

    printf("  Physical cores: %u\n",
           cpu.physical_cores);
    
    printf("  Total Usage:    %.2f%%\n",
           cpu_usage.total_usage);
    
    printf("  Per-CPU Usage\n");
    
    for (unsigned int i = 0; i < cpu_usage.cpu_count; i++) {
        printf("    CPU %-2u: %.2f%%\n",
               i,
               cpu_usage.cpu_usage[i]);
    }

    printf("\nMEMORY\n");

    printf("  Total:     %.2f GiB\n",
           (double) memory.total / KIB_PER_GIB);

    printf("  Used:      %.2f GiB\n",
           (double) memory.used / KIB_PER_GIB);

    printf("  Available: %.2f GiB\n",
           (double) memory.available / KIB_PER_GIB);

    printf("  Usage:     %.2f%%\n",
           memory.usage_percent);

    printf("\nSWAP\n");

    printf("  Total:     %.2f GiB\n",
           (double) memory.swap_total / KIB_PER_GIB);

    printf("  Used:      %.2f GiB\n",
           (double) memory.swap_used / KIB_PER_GIB);

    printf("  Usage:     %.2f%%\n",
           memory.swap_usage_percent);

    return 0;
}
