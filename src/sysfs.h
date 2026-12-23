#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "sysfs.h"

int sysfs_read_line(const char *path, char *buffer, size_t size) {
    if (path == NULL || buffer == NULL || size == 0) {
        return -1;
    }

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

int sysfs_read_long(const char *path, long *value) {
    char text[64];

    if (value == NULL || sysfs_read_line(path, text, sizeof(text)) != 0) {
        return -1;
    }

    char *end;
    long parsed = strtol(text, &end, 10);

    if (end == text) {
        return -1;
    }

    *value = parsed;
    return 0;
}
