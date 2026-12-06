/**
 * Minimal LTW plugin: counts glDrawElements calls and advertises an extension.
 *
 * Build (Android NDK):
 *   $NDK/toolchains/llvm/prebuilt/<host>/bin/aarch64-linux-android21-clang -shared -fPIC \
 *       -I ltw/src/main/tinywrapper docs/example_plugin.c -o libexample_plugin.so
 * Run:
 *   LTW_PLUGINS=/path/to/libexample_plugin.so
 */
#include <GLES3/gl3.h>
#include "ltw_plugin.h"

static void (*original_glDrawElements)(GLenum, GLsizei, GLenum, const void *);
static unsigned long draw_calls;

static void my_glDrawElements(GLenum mode, GLsizei count, GLenum type, const void *indices) {
    draw_calls++;
    original_glDrawElements(mode, count, type, indices);
}

uint32_t ltw_plugin_api_version(void) {
    return LTW_PLUGIN_API_VERSION;
}

int ltw_plugin_init(const ltw_api_t *api) {
    if(api->override_proc("glDrawElements", (void *) my_glDrawElements, (void **) &original_glDrawElements) != 0)
        return -1;
    if(original_glDrawElements == NULL) return -1;
    api->add_extension("GL_EXAMPLE_draw_counter");
    return 0;
}
