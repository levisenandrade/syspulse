#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "gpu.h"
#include "sysfs.h"

#define DRM_ROOT "/sys/class/drm"
#define CARD_PATH_LENGTH 512
#define DIR_PATH_LENGTH 1024
#define PATH_LENGTH 2048
#define PCI_VENDOR_AMD    0x1002L
#define PCI_VENDOR_INTEL  0x8086L
#define PCI_VENDOR_NVIDIA 0x10deL

const char *gpu_vendor_name(GPUVendor vendor) {
    switch (vendor) {
        case GPU_VENDOR_AMD:    return "AMD";
        case GPU_VENDOR_INTEL:  return "Intel";
        case GPU_VENDOR_NVIDIA: return "NVIDIA";
        default:                return "Unknown";
    }
}

static GPUVendor read_vendor(const char *device_path) {
    char path[PATH_LENGTH];
    char text[32];

    snprintf(path, sizeof(path), "%s/vendor", device_path);

    if (sysfs_read_line(path, text, sizeof(text)) != 0) {
        return GPU_VENDOR_UNKNOWN;
    }

    char *end;
    long id = strtol(text, &end, 16);

    if (end == text) {
        return GPU_VENDOR_UNKNOWN;
    }

    switch (id) {
        case PCI_VENDOR_AMD:    return GPU_VENDOR_AMD;
        case PCI_VENDOR_INTEL:  return GPU_VENDOR_INTEL;
        case PCI_VENDOR_NVIDIA: return GPU_VENDOR_NVIDIA;
        default:                return GPU_VENDOR_UNKNOWN;
    }
}

static int read_pp_dpm_active(const char *path, double *mhz) {
    FILE *file = fopen(path, "r");

    if (file == NULL) {
        return -1;
    }

    char line[128];
    int found = -1;

    while (fgets(line, sizeof(line), file) != NULL) {
        unsigned int level;
        double value;

        if (strchr(line, '*') != NULL &&
            sscanf(line, "%u: %lfMhz", &level, &value) == 2) {
            *mhz = value;
            found = 0;
            break;
        }
    }

    fclose(file);

    return found;
}

static int read_amd_hwmon_freq(const char *device_path,
                               const char *file_name, double *mhz) {
    char hwmon_root[DIR_PATH_LENGTH];

    snprintf(hwmon_root, sizeof(hwmon_root), "%s/hwmon", device_path);

    DIR *dir = opendir(hwmon_root);

    if (dir == NULL) {
        return -1;
    }

    struct dirent *entry;
    int found = -1;

    while ((entry = readdir(dir)) != NULL) {
        unsigned int id;
        int consumed = 0;

        if (sscanf(entry->d_name, "hwmon%u%n", &id, &consumed) != 1 ||
            entry->d_name[consumed] != '\0') {
            continue;
        }

        char path[PATH_LENGTH];
        long hertz;

        snprintf(path, sizeof(path), "%s/%s/%s",
                 hwmon_root, entry->d_name, file_name);

        if (sysfs_read_long(path, &hertz) == 0) {
            *mhz = (double) hertz / 1000000.0;
            found = 0;
            break;
        }
    }

    closedir(dir);

    return found;
}

static void read_amd(const char *device_path, GPUDevice *gpu) {
    char path[PATH_LENGTH];

    if (read_amd_hwmon_freq(device_path, "freq1_input",
                            &gpu->core_mhz) == 0) {
        gpu->has_core_clock = 1;
    }
    else {
        snprintf(path, sizeof(path), "%s/pp_dpm_sclk", device_path);
        gpu->has_core_clock =
            read_pp_dpm_active(path, &gpu->core_mhz) == 0;
    }

    if (read_amd_hwmon_freq(device_path, "freq2_input",
                            &gpu->mem_mhz) == 0) {
        gpu->has_mem_clock = 1;
    }
    else {
        snprintf(path, sizeof(path), "%s/pp_dpm_mclk", device_path);
        gpu->has_mem_clock =
            read_pp_dpm_active(path, &gpu->mem_mhz) == 0;
    }
}

static void read_intel(const char *card_path, GPUDevice *gpu) {
    static const char *const files[] = {
        "gt_cur_freq_mhz",
        "gt/gt0/rps_cur_freq_mhz"
    };

    for (unsigned int i = 0; i < sizeof(files) / sizeof(files[0]); i++) {
        char path[PATH_LENGTH];
        long mhz;

        snprintf(path, sizeof(path), "%s/%s", card_path, files[i]);

        if (sysfs_read_long(path, &mhz) == 0) {
            gpu->core_mhz = (double) mhz;
            gpu->has_core_clock = 1;
            return;
        }
    }
}

static void read_card(const char *root, const char *card_name,
                      unsigned int card_id, GPUInfo *info) {
    char card_path[CARD_PATH_LENGTH];
    char device_path[DIR_PATH_LENGTH];
    char path[PATH_LENGTH];

    snprintf(card_path, sizeof(card_path), "%s/%s", root, card_name);
    snprintf(device_path, sizeof(device_path), "%s/device", card_path);

    GPUVendor vendor = read_vendor(device_path);

    if (vendor == GPU_VENDOR_UNKNOWN) {
        return;
    }

    GPUDevice *gpu = &info->devices[info->count];

    *gpu = (GPUDevice){0};
    gpu->card_id = card_id;
    gpu->vendor = vendor;

    long busy;

    snprintf(path, sizeof(path), "%s/gpu_busy_percent", device_path);

    if (sysfs_read_long(path, &busy) == 0) {
        gpu->busy_percent = (double) busy;
        gpu->has_busy = 1;
    }

    if (vendor == GPU_VENDOR_AMD) {
        read_amd(device_path, gpu);
    }
    else if (vendor == GPU_VENDOR_INTEL) {
        read_intel(card_path, gpu);
    }

    info->count++;
}

static int compare_devices(const void *a, const void *b) {
    const GPUDevice *x = a;
    const GPUDevice *y = b;

    if (x->card_id != y->card_id) {
        return x->card_id < y->card_id ? -1 : 1;
    }

    return 0;
}

int get_gpu_info_from(const char *root, GPUInfo *info) {
    if (root == NULL || info == NULL) {
        return -1;
    }

    *info = (GPUInfo){0};

    DIR *dir = opendir(root);

    if (dir == NULL) {
        return 0;
    }

    struct dirent *entry;

    while ((entry = readdir(dir)) != NULL && info->count < MAX_GPUS) {
        unsigned int card_id;
        int consumed = 0;

        if (sscanf(entry->d_name, "card%u%n", &card_id, &consumed) != 1 ||
            entry->d_name[consumed] != '\0') {
            continue;
        }

        read_card(root, entry->d_name, card_id, info);
    }

    closedir(dir);

    qsort(info->devices, info->count,
          sizeof(info->devices[0]), compare_devices);

    return 0;
}

int get_gpu_info(GPUInfo *info) {
    return get_gpu_info_from(DRM_ROOT, info);
}
