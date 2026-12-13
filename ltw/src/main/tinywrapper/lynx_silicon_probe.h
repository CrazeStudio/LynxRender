#ifndef LYNX_SILICON_PROBE_H
#define LYNX_SILICON_PROBE_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    LYNX_GPU_UNKNOWN = 0,
    LYNX_GPU_ADRENO,
    LYNX_GPU_MALI,
    LYNX_GPU_XCLIPSE,
    LYNX_GPU_POWERVR
} LynxGpuVendor;

typedef enum {
    LYNX_MULTIDRAW_LOOP = 0,
    LYNX_MULTIDRAW_INDIRECT,
    LYNX_MULTIDRAW_COMPUTE
} LynxMultiDrawMode;

typedef struct {
    LynxGpuVendor vendor;
    int gpu_gen;                  /* e.g. 740 for Adreno 740, 78 for Mali-G78 */
    bool is_turnip_or_mesa;
    bool has_gles32;
    bool has_multi_draw_indirect;
    bool has_buffer_storage;
    bool has_coherent_storage;
    bool has_clip_cull_distance;
    bool has_texture_buffer;
    bool has_compute_shaders;
    bool has_khr_no_error;
    LynxMultiDrawMode multidraw_mode;
    uint32_t max_safe_indirect_draws; /* GPU watchdog guard */
    char renderer_str[128];
} LynxDeviceCaps;

/* Probes the active GLES context and populates device capabilities safely. */
void lynx_probe_device_caps(LynxDeviceCaps *caps);

/* Logs the detected profile and unlocked fast-paths. */
void lynx_log_device_caps(const LynxDeviceCaps *caps);

#ifdef __cplusplus
}
#endif

#endif /* LYNX_SILICON_PROBE_H */
