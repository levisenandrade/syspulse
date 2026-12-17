#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>

#include "cpu_usage.h"

typedef struct {
    uint64_t total;
    uint64_t idle;
} CPUStats;

static int read_cpu_stats(CPUStats *stats) {
    if (stats == NULL) {
        return -1;
    }

    FILE *file = fopen("/proc/stat", "r");

    if (file == NULL) {
        perror("Error opening /proc/stat");
        return -1;
    }

    char line[512];

    if (fgets(line, sizeof(line), file) == NULL) {
        fclose(file);
        fprintf(stderr, "Failed to read CPU statistics.\n");
        return -1;
    }

    fclose(file);

    if (strncmp(line, "cpu ", 4) != 0) {
        fprintf(stderr, "Invalid CPU statistics format.\n");
        return -1;
    }

    unsigned long long user;
    unsigned long long nice;
    unsigned long long system;
    unsigned long long idle;
    unsigned long long iowait;
    unsigned long long irq;
    unsigned long long softirq;
    unsigned long long steal;

    int fields = sscanf(
        line,
        "cpu %llu %llu %llu %llu %llu %llu %llu %llu",
        &user,
        &nice,
        &system,
        &idle,
        &iowait,
        &irq,
        &softirq,
        &steal
    );

    if (fields != 8) {
        fprintf(stderr, "Failed to parse CPU statistics.\n");
        return -1;
    }

    stats->total =
        user + nice + system + idle +
        iowait + irq + softirq + steal;

    stats->idle = idle + iowait;

    return 0;
}

int get_cpu_usage(CPUUsage *usage) {
    if (usage == NULL) {
        return -1;
    }

    CPUStats first;
    CPUStats second;

    if (read_cpu_stats(&first) != 0) {
        return -1;
    }

    sleep(1);

    if (read_cpu_stats(&second) != 0) {
        return -1;
    }

    if (second.total <= first.total ||
        second.idle < first.idle) {
        fprintf(stderr, "Invalid CPU statistics interval.\n");
        return -1;
    }

    uint64_t total_delta = second.total - first.total;
    uint64_t idle_delta = second.idle - first.idle;

    uint64_t busy_delta = total_delta - idle_delta;

    usage->usage_percent =
        ((double) busy_delta / (double) total_delta) * 100.0;

    return 0;
}
