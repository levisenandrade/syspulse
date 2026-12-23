#ifndef GPU_H
#define GPU_H

#define MAX_GPUS 8

typedef enum {
    GPU_VENDOR_UNKNOWN = 0,
    GPU_VENDOR_AMD,
    GPU_VENDOR_INTEL,
    GPU_VENDOR_NVIDIA
} GPUVendor;

typedef struct {
    unsigned int card_id;
    GPUVendor vendor;

    int has_core_clock;
    double core_mhz;

    int has_mem_clock;
    double mem_mhz;

    int has_busy;
    double busy_percent;
} GPUDevice;

typedef struct {
    GPUDevice devices[MAX_GPUS];
    unsigned int count;
} GPUInfo;

const char *gpu_vendor_name(GPUVendor vendor);

int get_gpu_info(GPUInfo *info);

int get_gpu_info_from(const char *root, GPUInfo *info);

#endif
