#include <stdio.h>
#include <string.h>

#include "cpuinfo.h"

#define MAX_CPU_ENTRIES 4096

typedef struct {
    unsigned int physical_id;
    unsigned int core_id;
} CoreEntry;

int get_cpu_info(CPUInfo *cpu) {
    if (cpu == NULL) {
        return -1;
    }

    FILE *file = fopen("/proc/cpuinfo", "r");

    if (file == NULL) {
        perror("Error opening /proc/cpuinfo");
        return -1;
    }

    *cpu = (CPUInfo){0};

    CoreEntry cores[MAX_CPU_ENTRIES];
    unsigned int core_count = 0;

    char line[512];

    unsigned int physical_id = 0;
    unsigned int core_id = 0;

    int has_physical_id = 0;
    int has_core_id = 0;

    while (fgets(line, sizeof(line), file) != NULL) {
        if (strncmp(line, "processor", 9) == 0) {
            cpu->logical_cpus++;
        }

        if (cpu->vendor[0] == '\0') {
            sscanf(line, "vendor_id : %127[^\n]", cpu->vendor);
        }

        if (cpu->model[0] == '\0') {
            sscanf(line, "model name : %255[^\n]", cpu->model);
        }

        if (sscanf(line, "physical id : %u", &physical_id) == 1) {
            has_physical_id = 1;
        }

        if (sscanf(line, "core id : %u", &core_id) == 1) {
            has_core_id = 1;
        }

        if (line[0] == '\n') {
            if (has_physical_id && has_core_id) {
                int already_found = 0;

                for (unsigned int i = 0; i < core_count; i++) {
                    if (cores[i].physical_id == physical_id &&
                        cores[i].core_id == core_id) {
                        already_found = 1;
                        break;
                    }
                }

                if (!already_found && core_count < MAX_CPU_ENTRIES) {
                    cores[core_count].physical_id = physical_id;
                    cores[core_count].core_id = core_id;
                    core_count++;
                }
            }

            has_physical_id = 0;
            has_core_id = 0;
        }
    }

    /* Process the final CPU entry if the file
       does not end with a blank line. */
    if (has_physical_id && has_core_id) {
        int already_found = 0;

        for (unsigned int i = 0; i < core_count; i++) {
            if (cores[i].physical_id == physical_id &&
                cores[i].core_id == core_id) {
                already_found = 1;
                break;
            }
        }

        if (!already_found && core_count < MAX_CPU_ENTRIES) {
            cores[core_count].physical_id = physical_id;
            cores[core_count].core_id = core_id;
            core_count++;
        }
    }

    int read_error = ferror(file);

    fclose(file);

    if (read_error || cpu->logical_cpus == 0) {
        fprintf(stderr, "Failed to read CPU information.\n");
        return -1;
    }

    cpu->physical_cores = core_count;

    return 0;
}
