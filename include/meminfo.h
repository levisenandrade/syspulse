#ifndef MEMINFO_H
#define MEMINFO_H

typedef struct {
    unsigned long total;          /* KiB */
    unsigned long available;      /* KiB */
    unsigned long used;           /* KiB */
    unsigned long swap_total;     /* KiB */
    unsigned long swap_free;      /* KiB */
    unsigned long swap_used;      /* KiB */
    double usage_percent;
    double swap_usage_percent;
} MemoryInfo;

int get_memory(MemoryInfo *memory);

#endif
