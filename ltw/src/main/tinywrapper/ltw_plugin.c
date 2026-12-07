/**
 * LTW plugin loader.
 * For use under LGPL-3.0
 */
#include <dlfcn.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ltw_plugin.h"
#include "ltw_plugin_internal.h"
#include "uniform_cache.h"
#include "egl.h"

#define LTW_MAX_OVERRIDES 128
#define LTW_MAX_EXTENSIONS 32
#define LTW_MAX_EXTENSION_LEN 64

typedef struct {
    char *name;
    void *fn;
} override_entry_t;

static override_entry_t overrides[LTW_MAX_OVERRIDES];
static size_t override_count;
static char *extensions[LTW_MAX_EXTENSIONS];
static size_t extension_count;
/* Registration is only possible while plugins are being initialized; the tables are read-only after. */
static bool registration_open = true;

eglMustCastToProperFunctionPointerType ltw_plugin_lookup(const char *name) {
    if(override_count == 0 || name == NULL) return NULL;
    for(size_t i = override_count; i > 0; i--) {
        if(!strcmp(overrides[i - 1].name, name))
            return (eglMustCastToProperFunctionPointerType) overrides[i - 1].fn;
    }
    return NULL;
}

size_t ltw_plugin_extension_count(void) {
    return extension_count;
}

const char *ltw_plugin_extension_at(size_t index) {
    return index < extension_count ? extensions[index] : NULL;
}

static void *api_get_host_proc(const char *name) {
    if(name == NULL) return NULL;
    return (void *) host_eglGetProcAddress(name);
}

static int api_override_proc(const char *name, void *fn, void **original) {
    if(!registration_open || name == NULL || fn == NULL) return -1;
    if(override_count >= LTW_MAX_OVERRIDES) return -1;
    char *copy = strdup(name);
    if(copy == NULL) return -1;
    if(original != NULL) {
        eglMustCastToProperFunctionPointerType previous = ltw_plugin_lookup(name);
        if(previous == NULL) previous = ltw_resolve_base(name);
        *original = (void *) previous;
    }
    overrides[override_count].name = copy;
    overrides[override_count].fn = fn;
    override_count++;
    return 0;
}

static int api_add_extension(const char *name) {
    if(!registration_open || name == NULL || name[0] == 0) return -1;
    if(strlen(name) >= LTW_MAX_EXTENSION_LEN || strchr(name, ' ') != NULL) return -1;
    for(size_t i = 0; i < extension_count; i++) {
        if(!strcmp(extensions[i], name)) return 0;
    }
    if(extension_count >= LTW_MAX_EXTENSIONS) return -1;
    char *copy = strdup(name);
    if(copy == NULL) return -1;
    extensions[extension_count++] = copy;
    return 0;
}

static int api_get_caps(ltw_caps_t *out) {
    if(out == NULL || out->struct_size < sizeof(ltw_caps_t)) return -1;
    if(current_context == NULL) return -1;
    out->es31 = current_context->es31;
    out->es32 = current_context->es32;
    out->buffer_storage = current_context->buffer_storage;
    out->multidraw_indirect = current_context->multidraw_indirect;
    out->multi_draw_arrays = current_context->multi_draw_arrays;
    out->base_instance = current_context->base_instance;
    out->clear_texture = current_context->clear_texture;
    out->timer_query = current_context->timer_query;
    out->shader_version = current_context->shader_version;
    return 0;
}

static void api_invalidate_state(void) {
    uniform_cache_invalidate_all();
}

static const ltw_api_t host_api = {
    .api_version = LTW_PLUGIN_API_VERSION,
    .struct_size = sizeof(ltw_api_t),
    .get_host_proc = api_get_host_proc,
    .override_proc = api_override_proc,
    .add_extension = api_add_extension,
    .get_caps = api_get_caps,
    .invalidate_state = api_invalidate_state,
};

static void rollback(size_t overrides_before, size_t extensions_before) {
    while(override_count > overrides_before) {
        override_count--;
        free(overrides[override_count].name);
        overrides[override_count].name = NULL;
        overrides[override_count].fn = NULL;
    }
    while(extension_count > extensions_before) {
        extension_count--;
        free(extensions[extension_count]);
        extensions[extension_count] = NULL;
    }
}

static void load_one(const char *path) {
    void *handle = dlopen(path, RTLD_NOW | RTLD_LOCAL);
    if(handle == NULL) {
        printf("LTW plugin: failed to load %s: %s\n", path, dlerror());
        return;
    }
    ltw_plugin_init_fn init = (ltw_plugin_init_fn) dlsym(handle, "ltw_plugin_init");
    if(init == NULL) {
        printf("LTW plugin: %s does not export ltw_plugin_init, skipping\n", path);
        dlclose(handle);
        return;
    }
    uint32_t (*get_version)(void) = (uint32_t (*)(void)) dlsym(handle, "ltw_plugin_api_version");
    uint32_t version = get_version != NULL ? get_version() : 1;
    if(version == 0 || version > LTW_PLUGIN_API_VERSION) {
        printf("LTW plugin: %s needs plugin API %u, this LTW provides %u, skipping\n",
               path, version, LTW_PLUGIN_API_VERSION);
        dlclose(handle);
        return;
    }
    size_t overrides_before = override_count;
    size_t extensions_before = extension_count;
    if(init(&host_api) != 0) {
        printf("LTW plugin: %s failed to initialize, skipping\n", path);
        rollback(overrides_before, extensions_before);
        dlclose(handle);
        return;
    }
    printf("LTW plugin: loaded %s (%zu overrides, %zu extensions)\n", path,
           override_count - overrides_before, extension_count - extensions_before);
}

void ltw_plugins_load(void) {
    const char *list = getenv("LTW_PLUGINS");
    if(list != NULL && list[0] != 0) {
        char *copy = strdup(list);
        if(copy != NULL) {
            char *save = NULL;
            for(char *path = strtok_r(copy, ":", &save); path != NULL; path = strtok_r(NULL, ":", &save)) {
                load_one(path);
            }
            free(copy);
        }
    }
    registration_open = false;
}
