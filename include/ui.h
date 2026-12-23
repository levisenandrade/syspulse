#ifndef UI_H
#define UI_H

#include "uptime.h"
#include "meminfo.h"
#include "cpuinfo.h"
#include "cpu_usage.h"
#include "hwmon.h"

int ui_init(void);
void ui_shutdown(void);

void ui_draw(const UptimeInfo *uptime,
             const MemoryInfo *memory,
             const CPUInfo *cpu,
             const CPUUsage *usage,
             const TempInfo *temps);

int ui_wait_key(int interval_ms);

#endif
