#include "lynx_thermal_guard.h"

#include <dlfcn.h>
#include <stddef.h>
#include <unistd.h>

/* Android NDK AThermalStatus values (API 30+) */
enum {
    ATHERMAL_STATUS_NONE = 0,
    ATHERMAL_STATUS_LIGHT = 1,
    ATHERMAL_STATUS_MODERATE = 2,
    ATHERMAL_STATUS_SEVERE = 3,
    ATHERMAL_STATUS_CRITICAL = 4,
    ATHERMAL_STATUS_EMERGENCY = 5,
    ATHERMAL_STATUS_SHUTDOWN = 6
};

typedef void AThermalManager;
typedef AThermalManager *(*PFN_AThermal_acquireManager)(void);
typedef void (*PFN_AThermal_releaseManager)(AThermalManager *);
typedef int (*PFN_AThermal_getCurrentThermalStatus)(AThermalManager *);

static void *g_libandroid = NULL;
static AThermalManager *g_thermal_mgr = NULL;
static PFN_AThermal_releaseManager g_release_fn = NULL;
static PFN_AThermal_getCurrentThermalStatus g_status_fn = NULL;

void lynx_thermal_init(void) {
    if (g_libandroid) return;
    g_libandroid = dlopen("libandroid.so", RTLD_LAZY);
    if (!g_libandroid) return;

    PFN_AThermal_acquireManager acquire_fn =
        (PFN_AThermal_acquireManager)dlsym(g_libandroid, "AThermal_acquireManager");
    g_release_fn =
        (PFN_AThermal_releaseManager)dlsym(g_libandroid, "AThermal_releaseManager");
    g_status_fn =
        (PFN_AThermal_getCurrentThermalStatus)dlsym(g_libandroid, "AThermal_getCurrentThermalStatus");

    if (acquire_fn && g_status_fn) {
        g_thermal_mgr = acquire_fn();
    }
}

void lynx_thermal_shutdown(void) {
    if (g_thermal_mgr && g_release_fn) {
        g_release_fn(g_thermal_mgr);
        g_thermal_mgr = NULL;
    }
    if (g_libandroid) {
        dlclose(g_libandroid);
        g_libandroid = NULL;
    }
    g_release_fn = NULL;
    g_status_fn = NULL;
}

LynxThermalBudget lynx_thermal_get_budget(void) {
    long cpu_cores = sysconf(_SC_NPROCESSORS_ONLN);
    uint32_t default_threads = (cpu_cores >= 8) ? 3 : ((cpu_cores >= 4) ? 2 : 1);

    LynxThermalBudget budget = {
        .tier = LYNX_THERMAL_COOL,
        .recommended_fsr_scale = 1.0f,
        .max_shader_compile_threads = default_threads,
        .max_disk_cache_mb = 256
    };

    if (!g_thermal_mgr || !g_status_fn) {
        return budget;
    }

    int status = g_status_fn(g_thermal_mgr);
    if (status >= ATHERMAL_STATUS_CRITICAL) {
        budget.tier = LYNX_THERMAL_CRITICAL;
        budget.recommended_fsr_scale = 0.70f;
        budget.max_shader_compile_threads = 1;
    } else if (status >= ATHERMAL_STATUS_SEVERE) {
        budget.tier = LYNX_THERMAL_HOT;
        budget.recommended_fsr_scale = 0.85f;
        budget.max_shader_compile_threads = 1;
    } else if (status >= ATHERMAL_STATUS_MODERATE) {
        budget.tier = LYNX_THERMAL_WARM;
        budget.recommended_fsr_scale = 1.0f;
        budget.max_shader_compile_threads = (default_threads > 1) ? (default_threads - 1) : 1;
    }

    return budget;
}
