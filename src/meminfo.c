#include <stdio.h>
#include <string.h>
#include "meminfo.h"

int get_memory(MemoryInfo *memory) {
    if (memory == NULL) {
        return -1;
    }

    FILE *file = fopen("/proc/meminfo", "r");

    if (file == NULL) {
        perror("Error opening /proc/meminfo");
        return -1;
    }

    *memory = (MemoryInfo){0};

    char line[256];
    char key[64];
    unsigned long value;

    unsigned int found = 0;

    while (fgets(line, sizeof(line), file) != NULL) {
        if (sscanf(line, "%63s %lu", key, &value) != 2) {
            continue;
        }

        if (strcmp(key, "MemTotal:") == 0) {
            memory->total = value;
            found |= 1u;
        }
        else if (strcmp(key, "MemAvailable:") == 0) {
            memory->available = value;
            found |= 2u;
        }
        else if (strcmp(key, "SwapTotal:") == 0) {
            memory->swap_total = value;
            found |= 4u;
        }
        else if (strcmp(key, "SwapFree:") == 0) {
            memory->swap_free = value;
            found |= 8u;
        }
    }

    int read_error = ferror(file);

    fclose(file);

    if (read_error || found != 15u ||
        memory->total == 0 ||
        memory->available > memory->total ||
        memory->swap_free > memory->swap_total) {

        fprintf(stderr, "Invalid memory information.\n");
        return -1;
    }

    memory->used = memory->total - memory->available;

    memory->swap_used =
        memory->swap_total - memory->swap_free;

    memory->usage_percent =
        ((double) memory->used /
         (double) memory->total) * 100.0;

    if (memory->swap_total > 0) {
        memory->swap_usage_percent =
            ((double) memory->swap_used /
             (double) memory->swap_total) * 100.0;
    }

    return 0;
}
