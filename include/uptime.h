#ifndef UPTIME_H
#define UPTIME_H

typedef struct {
    long days;
    int hours;
    int minutes;
    int seconds;
} UptimeInfo;

int get_uptime(UptimeInfo *uptime);

#endif
