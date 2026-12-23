#include <ncurses.h>
#include <string.h>

#include "ui.h"

#define KIB_PER_GIB 1048576.0
#define BAR_WIDTH 30

enum { PAIR_OK = 1, PAIR_WARN, PAIR_CRIT, PAIR_TITLE };

#define TEMP_WARN_C 70.0
#define TEMP_CRIT_C 85.0

static int bar_color(double percent) {
    if (percent >= 90.0) return PAIR_CRIT;
    if (percent >= 70.0) return PAIR_WARN;
    return PAIR_OK;
}

static int temp_color(double celsius) {
    if (celsius >= TEMP_CRIT_C) return PAIR_CRIT;
    if (celsius >= TEMP_WARN_C) return PAIR_WARN;
    return PAIR_OK;
}

static void draw_bar(int row, int col, const char *label, double percent) {
    if (percent < 0.0) percent = 0.0;
    if (percent > 100.0) percent = 100.0;

    int filled = (int)(percent / 100.0 * BAR_WIDTH + 0.5);

    mvprintw(row, col, "%-7s[", label);

    attron(COLOR_PAIR(bar_color(percent)));
    for (int i = 0; i < BAR_WIDTH; i++) {
        addch(i < filled ? '#' : ' ');
    }
    attroff(COLOR_PAIR(bar_color(percent)));

    printw("] %5.1f%%", percent);
}

int ui_init(void) {
    if (initscr() == NULL) {
        return -1;
    }

    cbreak();
    noecho();
    keypad(stdscr, TRUE);
    curs_set(0);

    if (has_colors()) {
        start_color();
        use_default_colors();
        init_pair(PAIR_OK, COLOR_GREEN, -1);
        init_pair(PAIR_WARN, COLOR_YELLOW, -1);
        init_pair(PAIR_CRIT, COLOR_RED, -1);
        init_pair(PAIR_TITLE, COLOR_CYAN, -1);
    }

    return 0;
}

void ui_shutdown(void) {
    endwin();
}

int ui_wait_key(int interval_ms) {
    timeout(interval_ms);
    return getch();
}

void ui_draw(const UptimeInfo *uptime,
             const MemoryInfo *memory,
             const CPUInfo *cpu,
             const CPUUsage *usage,
             const TempInfo *temps,
             const GPUInfo *gpus) {
    int row = 0;

    erase();

    attron(COLOR_PAIR(PAIR_TITLE) | A_BOLD);
    mvprintw(row++, 0, "SysPulse v0.1.0");
    attroff(COLOR_PAIR(PAIR_TITLE) | A_BOLD);
    mvprintw(row - 1, 20, "(press q to quit)");
    row++;

    mvprintw(row++, 0, "SYSTEM");
    mvprintw(row++, 2, "Uptime: %ldd %02dh %02dm %02ds",
             uptime->days, uptime->hours,
             uptime->minutes, uptime->seconds);
    row++;

    mvprintw(row++, 0, "CPU");
    mvprintw(row++, 2, "%s",
             cpu->model[0] != '\0' ? cpu->model : "Unknown model");
    mvprintw(row++, 2, "%u physical cores / %u logical CPUs",
             cpu->physical_cores, cpu->logical_cpus);
    draw_bar(row++, 2, "Total", usage->total_usage);

    for (unsigned int i = 0; i < usage->cpu_count; i++) {
        char label[16];
        snprintf(label, sizeof(label), "CPU %u", i);
        draw_bar(row++, 2, label, usage->cpu_usage[i]);
    }
    row++;

    mvprintw(row++, 0, "MEMORY");
    mvprintw(row++, 2, "RAM: %.2f / %.2f GiB",
             (double)memory->used / KIB_PER_GIB,
             (double)memory->total / KIB_PER_GIB);
    draw_bar(row++, 2, "RAM", memory->usage_percent);
    mvprintw(row++, 2, "Swap: %.2f / %.2f GiB",
             (double)memory->swap_used / KIB_PER_GIB,
             (double)memory->swap_total / KIB_PER_GIB);
    draw_bar(row++, 2, "Swap", memory->swap_usage_percent);
    row++;

    mvprintw(row++, 0, "GPU");

    if (gpus->count == 0) {
        mvprintw(row++, 2, "No GPU found");
    }

    for (unsigned int i = 0; i < gpus->count; i++) {
        const GPUDevice *gpu = &gpus->devices[i];

        mvprintw(row++, 2, "GPU %u (%s)", gpu->card_id,
                 gpu_vendor_name(gpu->vendor));

        if (gpu->has_core_clock) {
            mvprintw(row++, 4, "Core clock:   %7.0f MHz", gpu->core_mhz);
        }

        if (gpu->has_mem_clock) {
            mvprintw(row++, 4, "Memory clock: %7.0f MHz", gpu->mem_mhz);
        }

        if (gpu->has_busy) {
            draw_bar(row++, 4, "Load", gpu->busy_percent);
        }

        if (!gpu->has_core_clock && !gpu->has_mem_clock &&
            !gpu->has_busy) {
            mvprintw(row++, 4, gpu->vendor == GPU_VENDOR_NVIDIA
                         ? "Not supported yet (needs NVML)"
                         : "No readable counters");
        }
    }
    row++;

    mvprintw(row++, 0, "TEMPERATURES");

    if (temps->count == 0) {
        mvprintw(row++, 2, "No sensors found");
    }

    const char *last_chip = NULL;

    for (unsigned int i = 0; i < temps->count; i++) {
        const TempSensor *sensor = &temps->sensors[i];

        if (last_chip == NULL || strcmp(last_chip, sensor->chip) != 0) {
            mvprintw(row++, 2, "%s", sensor->chip);
            last_chip = sensor->chip;
        }

        mvprintw(row, 4, "%-20s", sensor->label);
        attron(COLOR_PAIR(temp_color(sensor->celsius)));
        printw("%6.1f C", sensor->celsius);
        attroff(COLOR_PAIR(temp_color(sensor->celsius)));
        row++;
    }

    refresh();
}
