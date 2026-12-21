#include <signal.h>
#include <stdio.h>

#include "cpu_usage.h"
#include "cpuinfo.h"
#include "meminfo.h"
#include "ui.h"
#include "uptime.h"

#define REFRESH_MS 1000

static volatile sig_atomic_t running = 1;

static void handle_signal(int sig) {
    (void) sig;
    running = 0;
}

static void install_signal_handlers(void) {
    struct sigaction action = {0};
    action.sa_handler = handle_signal;
    sigemptyset(&action.sa_mask);

    sigaction(SIGINT, &action, NULL);
    sigaction(SIGTERM, &action, NULL);
}

int main(void) {
    UptimeInfo uptime;
    MemoryInfo memory;
    CPUInfo cpu;
    CPUUsage cpu_usage;
    CPUMonitor cpu_monitor;

    if (get_cpu_info(&cpu) != 0) {
        return 1;
    }

    cpu_monitor_init(&cpu_monitor);

    install_signal_handlers();

    if (ui_init() != 0) {
        fprintf(stderr, "Falha ao iniciar a interface.\n");
        return 1;
    }

    int status = 0;

    while (running) {
        if (get_uptime(&uptime) != 0 ||
            get_memory(&memory) != 0 ||
            cpu_monitor_update(&cpu_monitor, &cpu_usage) != 0) {
            status = 1;
            break;
        }

        ui_draw(&uptime, &memory, &cpu, &cpu_usage);

        int key = ui_wait_key(REFRESH_MS);

        if (key == 'q' || key == 'Q') {
            break;
        }
    }

    ui_shutdown();

    if (status != 0) {
        fprintf(stderr, "Falha ao ler os dados do sistema.\n");
    }

    return status;
}
