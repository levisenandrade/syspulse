#include <stdio.h>
#include "uptime.h"
#include "meminfo.h"
#include "cpuinfo.h"

#define KIB_PER_GIB 1048576.0

int main(void) {
    printf("SysPulse v0.1.0\n\n");

    UptimeInfo uptime;
    MemoryInfo memory;

    if (get_uptime(&uptime) != 0) {
        return 1;
    }

    if (get_memory(&memory) != 0) {
        return 1;
    }

    printf("SYSTEM\n");

    printf("  Uptime: %ldd %02dh %02dm %02ds\n",
           uptime.days,
           uptime.hours,
           uptime.minutes,
           uptime.seconds);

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
