#include "lynx_silicon_probe.h"
#include "lynx_thermal_guard.h"

#include <stddef.h>

typedef struct {
    int api_version;
    void (*override_proc)(const char *name, void *fn);
    void (*add_extension)(const char *ext);
    void *(*get_caps)(void);
    void *(*get_host_proc)(const char *name);
} LtwPluginApi;

static LynxDeviceCaps g_device_caps;

void ltw_plugin_init(const LtwPluginApi *api) {
    if (!api) return;

    lynx_thermal_init();
    lynx_probe_device_caps(&g_device_caps);
    lynx_log_device_caps(&g_device_caps);

    if (api->add_extension) {
        if (g_device_caps.has_multi_draw_indirect) {
            api->add_extension("GL_ARB_multi_draw_indirect");
        }
        if (g_device_caps.has_clip_cull_distance) {
            api->add_extension("GL_ARB_clip_distance");
            api->add_extension("GL_ARB_cull_distance");
        }
        if (g_device_caps.has_coherent_storage) {
            api->add_extension("GL_ARB_buffer_storage");
        }
        if (g_device_caps.has_compute_shaders) {
            api->add_extension("GL_ARB_compute_shader");
            api->add_extension("GL_ARB_shader_storage_buffer_object");
        }
    }
}
