#ifndef LYNX_THERMAL_GUARD_H
#define LYNX_THERMAL_GUARD_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    LYNX_THERMAL_COOL = 0,     /* Full gate: 100% scale, max shader threads */
    LYNX_THERMAL_WARM = 1,     /* Mild load: keep 100% scale, trim background threads */
    LYNX_THERMAL_HOT = 2,      /* Step down internal FSR scale to 0.85x to avoid throttling */
    LYNX_THERMAL_CRITICAL = 3  /* Protect phone: 0.70x FSR scale, 1 background compile thread */
} LynxThermalTier;

typedef struct {
    LynxThermalTier tier;
    float recommended_fsr_scale;       /* 1.0f, 0.85f, or 0.70f */
    uint32_t max_shader_compile_threads;
    uint32_t max_disk_cache_mb;        /* LRU disk cache cap to protect storage & RAM */
} LynxThermalBudget;

/* Initializes Android NDK AThermal manager dynamically (safe on API 21+). */
void lynx_thermal_init(void);

/* Releases AThermal manager resources. */
void lynx_thermal_shutdown(void);

/* Queries current device thermal state and returns a safe performance budget. */
LynxThermalBudget lynx_thermal_get_budget(void);

#ifdef __cplusplus
}
#endif

#endif /* LYNX_THERMAL_GUARD_H */
