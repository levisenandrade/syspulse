#ifndef HWMON_H
#define HWMON_H

#define MAX_TEMP_SENSORS 64
#define TEMP_CHIP_LENGTH 64
#define TEMP_LABEL_LENGTH 64

typedef struct {
    char chip[TEMP_CHIP_LENGTH];     /* e.g. "coretemp", "k10temp", "nvme" */
    char label[TEMP_LABEL_LENGTH];   /* e.g. "Package id 0", or "temp1" */
    double celsius;
    unsigned int hwmon_id;           /* N in hwmonN (used for ordering) */
    unsigned int index;              /* N in tempN_input */
} TempSensor;

typedef struct {
    TempSensor sensors[MAX_TEMP_SENSORS];
    unsigned int count;
} TempInfo;

/* Reads every temperature sensor under /sys/class/hwmon.
   Having no sensors is not an error: count is simply 0. */
int get_temperatures(TempInfo *info);

/* Same as get_temperatures(), but with a custom hwmon root directory.
   Useful for testing with a fake directory tree. */
int get_temperatures_from(const char *root, TempInfo *info);

#endif
