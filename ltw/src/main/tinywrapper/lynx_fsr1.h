#ifndef LYNX_FSR1_H
#define LYNX_FSR1_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    bool initialized;
    uint32_t easu_program;
    uint32_t rcas_program;
    uint32_t intermediate_tex;
    uint32_t intermediate_fbo;
    uint32_t quad_vao;
    int cached_width;
    int cached_height;
    float current_scale;
} LynxFsr1State;

/* Initializes GLES 3.20 EASU + RCAS shaders for optional/thermal spatial upscaling. */
bool lynx_fsr1_init(LynxFsr1State *state);

/*
 * Performs EASU upscale + RCAS sharpening from src_tex (render_w x render_h)
 * into the default framebuffer (dst_w x dst_h).
 */
void lynx_fsr1_blit(LynxFsr1State *state,
                    uint32_t src_tex,
                    int render_w, int render_h,
                    int dst_w, int dst_h,
                    float sharpness);

void lynx_fsr1_destroy(LynxFsr1State *state);

#ifdef __cplusplus
}
#endif

#endif /* LYNX_FSR1_H */
