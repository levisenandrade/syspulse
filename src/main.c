#include <stdio.h>

int main(void) {
    printf("SysPulse v0.1.0\n\n");

    int hours, minutes, seconds;
    double value;

    FILE *file = fopen("/proc/uptime", "r");

    if (file == NULL) {
        perror("Error opening /proc/uptime");
        return 1;
    }

    if (fscanf(file, "%lf", &value) != 1) {
        fprintf(stderr, "Failed to read system uptime.\n");
        fclose(file);
        return 1;
    }

    fclose(file);

    long total = (long) value;

    hours = total / 3600;
    minutes = (total / 60) % 60;
    seconds = total % 60;

    printf("System uptime: %02dh %02dm %02ds\n",
           hours, minutes, seconds);

    return 0;
}
