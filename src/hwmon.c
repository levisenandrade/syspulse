#include <dirent.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "hwmon.h"

#define HWMON_ROOT "/sys/class/hwmon"
#define DIR_PATH_LENGTH 512
#define PATH_LENGTH 1024

static int read_line(const char *path, char *buffer, size_t size) {
    FILE *file = fopen(path, "r");

    if (file == NULL) {
        return -1;
    }

    if (fgets(buffer, (int) size, file) == NULL) {
        fclose(file);
        return -1;
    }

    fclose(file);

    buffer[strcspn(buffer, "\n")] = '\0';

    return 0;
}

static int parse_temp_input_name(const char *name, unsigned int *index) {
    unsigned int n;
    int consumed = 0;

    if (sscanf(name, "temp%u_input%n", &n, &consumed) != 1 ||
        name[consumed] != '\0') {
        return -1;
    }

    *index = n;
    return 0;
}

static int compare_sensors(const void *a, const void *b) {
    const TempSensor *x = a;
    const TempSensor *y = b;

    int by_chip = strcmp(x->chip, y->chip);

    if (by_chip != 0) {
        return by_chip;
    }

    if (x->hwmon_id != y->hwmon_id) {
        return x->hwmon_id < y->hwmon_id ? -1 : 1;
    }

    if (x->index != y->index) {
        return x->index < y->index ? -1 : 1;
    }

    return 0;
}

static void read_chip(const char *root, const char *dir_name,
                      unsigned int hwmon_id, TempInfo *info) {
    char dir_path[DIR_PATH_LENGTH];
    char path[PATH_LENGTH];
    char chip[TEMP_CHIP_LENGTH];

    snprintf(dir_path, sizeof(dir_path), "%s/%s", root, dir_name);

    snprintf(path, sizeof(path), "%s/name", dir_path);

    if (read_line(path, chip, sizeof(chip)) != 0) {
        snprintf(chip, sizeof(chip), "%s", dir_name);
    }

    DIR *dir = opendir(dir_path);

    if (dir == NULL) {
        return;
    }

    struct dirent *entry;

    while ((entry = readdir(dir)) != NULL &&
           info->count < MAX_TEMP_SENSORS) {
        unsigned int index;

        if (parse_temp_input_name(entry->d_name, &index) != 0) {
            continue;
        }

        char value_text[32];

        snprintf(path, sizeof(path), "%s/%s", dir_path, entry->d_name);

        if (read_line(path, value_text, sizeof(value_text)) != 0) {
            continue;
        }

        char *end;
        long millidegrees = strtol(value_text, &end, 10);

        if (end == value_text) {
            continue;
        }

        TempSensor *sensor = &info->sensors[info->count];

        *sensor = (TempSensor){0};

        snprintf(sensor->chip, sizeof(sensor->chip), "%s", chip);

        snprintf(path, sizeof(path), "%s/temp%u_label", dir_path, index);

        if (read_line(path, sensor->label, sizeof(sensor->label)) != 0 ||
            sensor->label[0] == '\0') {
            snprintf(sensor->label, sizeof(sensor->label),
                     "temp%u", index);
        }

        sensor->celsius = (double) millidegrees / 1000.0;
        sensor->hwmon_id = hwmon_id;
        sensor->index = index;

        info->count++;
    }

    closedir(dir);
}

int get_temperatures_from(const char *root, TempInfo *info) {
    if (root == NULL || info == NULL) {
        return -1;
    }

    *info = (TempInfo){0};

    DIR *dir = opendir(root);

    if (dir == NULL) {
        return 0;
    }

    struct dirent *entry;

    while ((entry = readdir(dir)) != NULL) {
        unsigned int hwmon_id;
        int consumed = 0;

        if (sscanf(entry->d_name, "hwmon%u%n",
                   &hwmon_id, &consumed) != 1 ||
            entry->d_name[consumed] != '\0') {
            continue;
        }

        read_chip(root, entry->d_name, hwmon_id, info);
    }

    closedir(dir);

    qsort(info->sensors, info->count,
          sizeof(info->sensors[0]), compare_sensors);

    return 0;
}

int get_temperatures(TempInfo *info) {
    return get_temperatures_from(HWMON_ROOT, info);
}
