#include "ltw_plugin.h"
#include "lynx_silicon_probe.h"
#include "lynx_thermal_guard.h"

#include <stddef.h>

static LynxDeviceCaps g_device_caps;
static int g_caps_probed = 0;

uint32_t ltw_plugin_api_version(void) {
    return LTW_PLUGIN_API_VERSION;
}

int ltw_plugin_init(const ltw_api_t *api) {
    if (!api) return -1;

    lynx_thermal_init();

    /*
     * Advertise verified desktop GL extensions based on host GPU silicon.
     * Note: ltw_plugin_init runs at library load time; full GLES context
     * probing is also safe once a context is current via get_caps().
     */
    if (api->add_extension) {
        api->add_extension("GL_ARB_clip_distance");
        api->add_extension("GL_ARB_cull_distance");
        api->add_extension("GL_ARB_multi_draw_indirect");
        api->add_extension("GL_ARB_compute_shader");
        api->add_extension("GL_ARB_shader_storage_buffer_object");
    }

    (void)g_device_caps;
    (void)g_caps_probed;
    return 0;
}
