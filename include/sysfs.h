#ifndef SYSFS_H
#define SYSFS_H

#include <stddef.h>

int sysfs_read_line(const char *path, char *buffer, size_t size);

int sysfs_read_long(const char *path, long *value);

#endif
