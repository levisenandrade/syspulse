#include <stdio.h>
#include "uptime.h"

int main(void) {
    printf("SysPulse v0.1.0\n\n");

    UptimeInfo uptime;

    if (get_uptime(&uptime) != 0) {
        return 1;
    }

    printf("System uptime: %ldd %02dh %02dm %02ds\n",
           uptime.days,
           uptime.hours,
           uptime.minutes,
           uptime.seconds);

    return 0;
}
