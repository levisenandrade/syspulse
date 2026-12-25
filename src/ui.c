#include <ncurses.h>
#include <string.h>

#include "ui.h"

#define KIB_PER_GIB 1048576.0
#define BAR_WIDTH 30

/* Width of one "label [bar]  xx.x%" block, plus a gap. */
#define BAR_BLOCK_WIDTH 50

/* The per-core bars use two columns when the terminal is this wide. */
#define TWO_COLUMN_MIN_WIDTH (2 * BAR_BLOCK_WIDTH)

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

/* Every drawing function checks this first. Writing below the last
   line of the terminal would not just fail: a cursor-relative call such
   as printw() would keep printing on whatever line the cursor was on. */
static int row_visible(int row) {
    return row >= 0 && row < getmaxy(stdscr);
}

static void draw_bar(int row, int col, const char *label, double percent) {
    if (!row_visible(row)) {
        return;
    }

    if (percent < 0.0) percent = 0.0;
    if (percent > 100.0) percent = 100.0;

    int filled = (int)(percent / 100.0 * BAR_WIDTH + 0.5);
    int bar_start = col + 8;

    mvprintw(row, col, "%-7s[", label);

    attron(COLOR_PAIR(bar_color(percent)));
    for (int i = 0; i < filled; i++) {
        mvaddch(row, bar_start + i, '#');
    }
    attroff(COLOR_PAIR(bar_color(percent)));

    mvprintw(row, bar_start + BAR_WIDTH, "] %5.1f%%", percent);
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
    int two_columns = getmaxx(stdscr) >= TWO_COLUMN_MIN_WIDTH;

    erase();

    if (row_visible(row)) {
        attron(COLOR_PAIR(PAIR_TITLE) | A_BOLD);
        mvprintw(row, 0, "SysPulse v0.1.0");
        attroff(COLOR_PAIR(PAIR_TITLE) | A_BOLD);
        mvprintw(row, 20, "(press q to quit)");
    }
    row += 2;

    if (row_visible(row)) mvprintw(row, 0, "SYSTEM");
    row++;
    if (row_visible(row)) {
        mvprintw(row, 2, "Uptime: %ldd %02dh %02dm %02ds",
                 uptime->days, uptime->hours,
                 uptime->minutes, uptime->seconds);
    }
    row += 2;

    if (row_visible(row)) mvprintw(row, 0, "CPU");
    row++;
    if (row_visible(row)) {
        mvprintw(row, 2, "%s",
                 cpu->model[0] != '\0' ? cpu->model : "Unknown model");
    }
    row++;
    if (row_visible(row)) {
        mvprintw(row, 2, "%u physical cores / %u logical CPUs",
                 cpu->physical_cores, cpu->logical_cpus);
    }
    row++;
    draw_bar(row++, 2, "Total", usage->total_usage);

    for (unsigned int i = 0; i < usage->cpu_count; i++) {
        char label[16];
        snprintf(label, sizeof(label), "CPU %u", i);

        if (two_columns) {
            /* Even cores on the left, odd cores on the right. */
            draw_bar(row, 2 + (int)(i % 2) * BAR_BLOCK_WIDTH,
                     label, usage->cpu_usage[i]);

            if (i % 2 == 1) {
                row++;
            }
        }
        else {
            draw_bar(row++, 2, label, usage->cpu_usage[i]);
        }
    }

    if (two_columns && usage->cpu_count % 2 == 1) {
        row++;
    }
    row++;

    if (row_visible(row)) mvprintw(row, 0, "MEMORY");
    row++;
    if (row_visible(row)) {
        mvprintw(row, 2, "RAM: %.2f / %.2f GiB",
                 (double)memory->used / KIB_PER_GIB,
                 (double)memory->total / KIB_PER_GIB);
    }
    row++;
    draw_bar(row++, 2, "RAM", memory->usage_percent);
    if (row_visible(row)) {
        mvprintw(row, 2, "Swap: %.2f / %.2f GiB",
                 (double)memory->swap_used / KIB_PER_GIB,
                 (double)memory->swap_total / KIB_PER_GIB);
    }
    row++;
    draw_bar(row++, 2, "Swap", memory->swap_usage_percent);
    row++;

    if (row_visible(row)) mvprintw(row, 0, "GPU");
    row++;

    if (gpus->count == 0 && row_visible(row)) {
        mvprintw(row, 2, "No GPU found");
    }
    if (gpus->count == 0) {
        row++;
    }

    for (unsigned int i = 0; i < gpus->count; i++) {
        const GPUDevice *gpu = &gpus->devices[i];

        if (row_visible(row)) {
            mvprintw(row, 2, "GPU %u (%s)", gpu->card_id,
                     gpu_vendor_name(gpu->vendor));
        }
        row++;

        if (gpu->has_core_clock) {
            if (row_visible(row)) {
                mvprintw(row, 4, "Core clock:   %7.0f MHz", gpu->core_mhz);
            }
            row++;
        }

        if (gpu->has_mem_clock) {
            if (row_visible(row)) {
                mvprintw(row, 4, "Memory clock: %7.0f MHz", gpu->mem_mhz);
            }
            row++;
        }

        if (gpu->has_busy) {
            draw_bar(row++, 4, "Load", gpu->busy_percent);
        }

        if (!gpu->has_core_clock && !gpu->has_mem_clock &&
            !gpu->has_busy) {
            if (row_visible(row)) {
                mvprintw(row, 4, "%s", gpu->vendor == GPU_VENDOR_NVIDIA
                             ? "Not supported yet (needs NVML)"
                             : "No readable counters");
            }
            row++;
        }
    }
    row++;

    if (row_visible(row)) mvprintw(row, 0, "TEMPERATURES");
    row++;

    if (temps->count == 0) {
        if (row_visible(row)) mvprintw(row, 2, "No sensors found");
        row++;
    }

    const char *last_chip = NULL;

    for (unsigned int i = 0; i < temps->count; i++) {
        const TempSensor *sensor = &temps->sensors[i];

        if (last_chip == NULL || strcmp(last_chip, sensor->chip) != 0) {
            if (row_visible(row)) mvprintw(row, 2, "%s", sensor->chip);
            row++;
            last_chip = sensor->chip;
        }

        if (row_visible(row)) {
            mvprintw(row, 4, "%-20s", sensor->label);
            attron(COLOR_PAIR(temp_color(sensor->celsius)));
            mvprintw(row, 24, "%6.1f C", sensor->celsius);
            attroff(COLOR_PAIR(temp_color(sensor->celsius)));
        }
        row++;
    }

    /* Something did not fit: say so on the last line. */
    if (row > getmaxy(stdscr)) {
        int last = getmaxy(stdscr) - 1;

        attron(A_REVERSE);
        mvprintw(last, 0, " Terminal too small: enlarge it to see more ");
        attroff(A_REVERSE);
    }

    refresh();
}
