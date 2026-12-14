#include "lynx_silicon_probe.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Minimal GLES3 / EGL declarations to keep this file self-contained */
typedef unsigned int GLenum;
typedef unsigned char GLubyte;
typedef int GLint;

#define GL_VENDOR     0x1F00
#define GL_RENDERER   0x1F01
#define GL_VERSION    0x1F02
#define GL_EXTENSIONS 0x1F03
#define GL_NUM_EXTENSIONS 0x821D

extern const GLubyte *glGetString(GLenum name);
extern const GLubyte *glGetStringi(GLenum name, GLenum index);
extern void glGetIntegerv(GLenum pname, GLint *data);

static bool has_extension(const char *ext_name) {
    GLint num_ext = 0;
    glGetIntegerv(GL_NUM_EXTENSIONS, &num_ext);
    if (num_ext > 0) {
        for (GLint i = 0; i < num_ext; i++) {
            const char *ext = (const char *)glGetStringi(GL_EXTENSIONS, (GLenum)i);
            if (ext && strcmp(ext, ext_name) == 0) {
                return true;
            }
        }
        return false;
    }
    const char *exts = (const char *)glGetString(GL_EXTENSIONS);
    if (!exts) return false;
    const char *match = strstr(exts, ext_name);
    while (match) {
        size_t len = strlen(ext_name);
        bool left_ok = (match == exts) || (match[-1] == ' ');
        bool right_ok = (match[len] == '\0') || (match[len] == ' ');
        if (left_ok && right_ok) return true;
        match = strstr(match + len, ext_name);
    }
    return false;
}

static int extract_first_number(const char *s) {
    while (*s && !isdigit((unsigned char)*s)) s++;
    if (!*s) return 0;
    return atoi(s);
}

void lynx_probe_device_caps(LynxDeviceCaps *caps) {
    if (!caps) return;
    memset(caps, 0, sizeof(*caps));

    const char *vendor = (const char *)glGetString(GL_VENDOR);
    const char *renderer = (const char *)glGetString(GL_RENDERER);
    const char *version = (const char *)glGetString(GL_VERSION);

    if (renderer) {
        snprintf(caps->renderer_str, sizeof(caps->renderer_str), "%s", renderer);
    } else {
        snprintf(caps->renderer_str, sizeof(caps->renderer_str), "Unknown GPU");
    }

    /* 1. Identify GPU Vendor & Generation */
    if (renderer && (strstr(renderer, "Adreno") || strstr(renderer, "Freedreno") || strstr(renderer, "Turnip"))) {
        caps->vendor = LYNX_GPU_ADRENO;
        caps->gpu_gen = extract_first_number(renderer);
        caps->is_turnip_or_mesa = (strstr(renderer, "Turnip") != NULL ||
                                   strstr(renderer, "Freedreno") != NULL ||
                                   (vendor && strstr(vendor, "Mesa") != NULL));
    } else if (renderer && (strstr(renderer, "Mali") || strstr(renderer, "Immortalis"))) {
        caps->vendor = LYNX_GPU_MALI;
        caps->gpu_gen = extract_first_number(renderer);
    } else if (renderer && (strstr(renderer, "Xclipse") || strstr(renderer, "AMD"))) {
        caps->vendor = LYNX_GPU_XCLIPSE;
        caps->gpu_gen = extract_first_number(renderer);
    } else if (renderer && strstr(renderer, "PowerVR")) {
        caps->vendor = LYNX_GPU_POWERVR;
        caps->gpu_gen = extract_first_number(renderer);
    }

    /* 2. Check GLES 3.2 & Hardware Extensions */
    caps->has_gles32 = (version && strstr(version, "3.2") != NULL);
    caps->has_multi_draw_indirect = has_extension("GL_EXT_multi_draw_indirect");
    caps->has_buffer_storage = has_extension("GL_EXT_buffer_storage");
    caps->has_clip_cull_distance = has_extension("GL_EXT_clip_cull_distance");
    caps->has_texture_buffer = caps->has_gles32 || has_extension("GL_EXT_texture_buffer") || has_extension("GL_OES_texture_buffer");
    caps->has_compute_shaders = caps->has_gles32;
    caps->has_khr_no_error = has_extension("GL_KHR_no_error");

    /* 3. Silicon-Specific Fast-Path & Safety Guards */
    caps->max_safe_indirect_draws = 4096; /* Prevents GPU watchdog timeouts */

    if (caps->vendor == LYNX_GPU_ADRENO) {
        /* Adreno 740 stock drivers have known coherent buffer storage bugs */
        bool adreno_740_bug = (!caps->is_turnip_or_mesa && caps->gpu_gen == 740);
        caps->has_coherent_storage = caps->has_buffer_storage && !adreno_740_bug;
        caps->multidraw_mode = caps->has_multi_draw_indirect ? LYNX_MULTIDRAW_INDIRECT : LYNX_MULTIDRAW_LOOP;
        if (caps->gpu_gen >= 700 || caps->is_turnip_or_mesa) {
            caps->max_safe_indirect_draws = 16384;
        }
    } else if (caps->vendor == LYNX_GPU_MALI) {
        /* Mali drivers often stall on coherent buffer storage; prefer staging ring */
        caps->has_coherent_storage = false;
        if (caps->has_multi_draw_indirect) {
            caps->multidraw_mode = LYNX_MULTIDRAW_INDIRECT;
        } else if (caps->has_compute_shaders) {
            caps->multidraw_mode = LYNX_MULTIDRAW_COMPUTE;
        } else {
            caps->multidraw_mode = LYNX_MULTIDRAW_LOOP;
        }
    } else if (caps->vendor == LYNX_GPU_XCLIPSE) {
        caps->has_coherent_storage = caps->has_buffer_storage;
        caps->multidraw_mode = caps->has_multi_draw_indirect ? LYNX_MULTIDRAW_INDIRECT : LYNX_MULTIDRAW_COMPUTE;
        caps->max_safe_indirect_draws = 16384;
    } else {
        /* Conservative safe path for PowerVR / Unknown */
        caps->has_coherent_storage = false;
        caps->multidraw_mode = LYNX_MULTIDRAW_LOOP;
        caps->max_safe_indirect_draws = 2048;
    }

    /* Allow explicit user/launcher env overrides */
    const char *env_hide_buf = getenv("LTW_HIDE_BUFFER_STORAGE");
    if (env_hide_buf && strcmp(env_hide_buf, "1") == 0) {
        caps->has_buffer_storage = false;
        caps->has_coherent_storage = false;
    }
    const char *env_md_loop = getenv("LTW_MULTIDRAW_LOOP");
    if (env_md_loop && strcmp(env_md_loop, "1") == 0) {
        caps->multidraw_mode = LYNX_MULTIDRAW_LOOP;
    }
}

void lynx_log_device_caps(const LynxDeviceCaps *caps) {
    if (!caps) return;
    fprintf(stderr,
            "[LYNX] GPU: %s (gen=%d, turnip=%d) | GLES3.2=%d | IndirectMD=%d | CoherentBuf=%d | ClipCull=%d | MaxDrawBatch=%u\n",
            caps->renderer_str,
            caps->gpu_gen,
            caps->is_turnip_or_mesa ? 1 : 0,
            caps->has_gles32 ? 1 : 0,
            caps->multidraw_mode,
            caps->has_coherent_storage ? 1 : 0,
            caps->has_clip_cull_distance ? 1 : 0,
            caps->max_safe_indirect_draws);
}
