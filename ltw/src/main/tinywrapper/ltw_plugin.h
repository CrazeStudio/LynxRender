/**
 * LTW plugin API (public header, version 1).
 *
 * A plugin is a shared library (.so) that exports:
 *
 *   uint32_t ltw_plugin_api_version(void);          // optional, defaults to 1
 *   int      ltw_plugin_init(const ltw_api_t *api);  // required, return 0 on success
 *
 * Plugins are loaded once, at library load time, from the colon separated list of paths in the
 * LTW_PLUGINS environment variable. All registration (override_proc, add_extension) must happen
 * inside ltw_plugin_init(); the tables are frozen afterwards so lookups need no locking.
 *
 * For use under LGPL-3.0
 */
#ifndef LTW_PLUGIN_H
#define LTW_PLUGIN_H

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define LTW_PLUGIN_API_VERSION 1u

typedef struct {
    uint32_t struct_size;      /* set to sizeof(ltw_caps_t) before calling get_caps */
    int es31;                  /* host is OpenGL ES 3.1 or newer */
    int es32;                  /* host is OpenGL ES 3.2 or newer */
    int buffer_storage;        /* GL_EXT_buffer_storage */
    int multidraw_indirect;    /* GL_EXT_multi_draw_indirect */
    int multi_draw_arrays;     /* GL_EXT_multi_draw_arrays */
    int base_instance;         /* GL_EXT_base_instance */
    int clear_texture;         /* GL_EXT_clear_texture */
    int timer_query;           /* GL_EXT_disjoint_timer_query */
    int shader_version;        /* ESSL version, e.g. 310 */
} ltw_caps_t;

typedef struct ltw_api {
    uint32_t api_version;
    uint32_t struct_size;

    /* Resolve a function straight from the host driver (bypasses LTW and every plugin). */
    void *(*get_host_proc)(const char *name);

    /*
     * Replace the function that LTW hands out for `name` through eglGetProcAddress /
     * glXGetProcAddress (this is what LWJGL uses). `*original` receives the function that would
     * have been returned otherwise (the previous plugin's override, LTW's own implementation or the
     * host driver's). It is NULL if nothing provides `name`, which lets a plugin add new functions.
     * Returns 0 on success, -1 on failure.
     */
    int (*override_proc)(const char *name, void *fn, void **original);

    /* Add an extension name to GL_EXTENSIONS / glGetStringi. Returns 0 on success. */
    int (*add_extension)(const char *name);

    /* Query the capabilities of the context current on the calling thread. Returns 0 on success. */
    int (*get_caps)(ltw_caps_t *out);

    /*
     * Call this after changing GL state through get_host_proc() functions behind LTW's back (for example setting
     * uniforms or switching programs with the raw driver functions). LTW caches some state, such as uniform
     * values, and forgets it when you call this.
     */
    void (*invalidate_state)(void);
} ltw_api_t;

typedef int (*ltw_plugin_init_fn)(const ltw_api_t *api);

#ifdef __cplusplus
}
#endif

#endif /* LTW_PLUGIN_H */
