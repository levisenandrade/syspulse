#include <stdio.h>
#include <stdint.h>
#include <string.h>

#include "cpu_usage.h"

static int read_cpu_stats(CPUData *data) {
    if (data == NULL) {
        return -1;
    }

    FILE *file = fopen("/proc/stat", "r");

    if (file == NULL) {
        perror("Error opening /proc/stat");
        return -1;
    }

    *data = (CPUData){0};

    char line[512];

    while (fgets(line, sizeof(line), file) != NULL) {
        unsigned long long user;
        unsigned long long nice;
        unsigned long long system;
        unsigned long long idle;
        unsigned long long iowait;
        unsigned long long irq;
        unsigned long long softirq;
        unsigned long long steal;

        if (strncmp(line, "cpu ", 4) == 0) {
            int fields = sscanf(
                line,
                "cpu %llu %llu %llu %llu %llu %llu %llu %llu",
                &user, &nice, &system, &idle,
                &iowait, &irq, &softirq, &steal
            );

            if (fields != 8) {
                fclose(file);
                fprintf(stderr, "Failed to parse total CPU statistics.\n");
                return -1;
            }

            data->total.total =
                user + nice + system + idle +
                iowait + irq + softirq + steal;

            data->total.idle = idle + iowait;
        }
        else if (strncmp(line, "cpu", 3) == 0) {
            unsigned int cpu_id;

            int fields = sscanf(
                line,
                "cpu%u %llu %llu %llu %llu %llu %llu %llu %llu",
                &cpu_id,
                &user, &nice, &system, &idle,
                &iowait, &irq, &softirq, &steal
            );

            if (fields != 9 || cpu_id >= MAX_LOGICAL_CPUS) {
                continue;
            }

            CPUStats *stats = &data->logical[cpu_id];

            stats->total =
                user + nice + system + idle +
                iowait + irq + softirq + steal;

            stats->idle = idle + iowait;

            if (cpu_id + 1 > data->count) {
                data->count = cpu_id + 1;
            }
        }
    }

    int read_error = ferror(file);

    fclose(file);

    if (read_error || data->total.total == 0 ||
        data->count == 0) {
        fprintf(stderr, "Failed to read CPU statistics.\n");
        return -1;
    }

    return 0;
}

static double calculate_usage(CPUStats first, CPUStats second) {
    if (second.total < first.total || second.idle < first.idle) {
        return -1.0;
    }

    uint64_t total_delta = second.total - first.total;
    uint64_t idle_delta = second.idle - first.idle;

    if (total_delta == 0 || idle_delta > total_delta) {
        return 0.0;
    }

    uint64_t busy_delta = total_delta - idle_delta;

    return ((double) busy_delta / (double) total_delta) * 100.0;
}

void cpu_monitor_init(CPUMonitor *monitor) {
    if (monitor != NULL) {
        *monitor = (CPUMonitor){0};
    }
}

int cpu_monitor_update(CPUMonitor *monitor, CPUUsage *usage) {
    if (monitor == NULL || usage == NULL) {
        return -1;
    }

    CPUData current;

    if (read_cpu_stats(&current) != 0) {
        return -1;
    }

    *usage = (CPUUsage){0};
    usage->cpu_count = current.count;

    if (!monitor->has_prev) {
        monitor->prev = current;
        monitor->has_prev = 1;
        return 0;
    }

    double total_usage = calculate_usage(monitor->prev.total,
                                         current.total);

    if (total_usage < 0.0) {
        monitor->prev = current;
        return 0;
    }

    usage->total_usage = total_usage;

    for (unsigned int i = 0; i < current.count; i++) {
        double value = calculate_usage(monitor->prev.logical[i],
                                       current.logical[i]);
        
        usage->cpu_usage[i] = value < 0.0 ? 0.0 : value;
    }

    monitor->prev = current;

    return 0;
}
