#include <stdio.h>
#include "uptime.h"

int get_uptime(UptimeInfo *uptime) {
    if (uptime == NULL) {
        return -1;
    }

    FILE *file = fopen("/proc/uptime", "r");

    if (file == NULL) {
        perror("Error opening /proc/uptime");
        return -1;
    }

    double value;

    if (fscanf(file, "%lf", &value) != 1) {
        fprintf(stderr, "Failed to read system uptime.\n");
        fclose(file);
        return -1;
    }

    fclose(file);

    long total_seconds = (long) value;

    uptime->days = total_seconds / 86400;
    uptime->hours = (int)((total_seconds / 3600) % 24);
    uptime->minutes = (int)((total_seconds / 60) % 60);
    uptime->seconds = (int)(total_seconds % 60);

    return 0;
}
