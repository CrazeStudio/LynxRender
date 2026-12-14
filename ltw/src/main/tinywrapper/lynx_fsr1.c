#include "lynx_fsr1.h"
#include <string.h>

typedef unsigned int GLenum;
typedef unsigned int GLuint;
typedef int GLint;
typedef int GLsizei;
typedef char GLchar;

#define GL_VERTEX_SHADER   0x8B31
#define GL_FRAGMENT_SHADER 0x8B30
#define GL_COMPILE_STATUS  0x8B81
#define GL_LINK_STATUS     0x8B82
#define GL_TEXTURE_2D      0x0DE1
#define GL_FRAMEBUFFER     0x8D40
#define GL_COLOR_ATTACHMENT0 0x8CE0
#define GL_RGBA16F         0x881A
#define GL_RGBA            0x1908
#define GL_HALF_FLOAT      0x140B
#define GL_TEXTURE_MIN_FILTER 0x2801
#define GL_TEXTURE_MAG_FILTER 0x2800
#define GL_LINEAR          0x2601
#define GL_TRIANGLES       0x0004
#define GL_TEXTURE0        0x84C0

extern GLuint glCreateShader(GLenum type);
extern void glShaderSource(GLuint shader, GLsizei count, const GLchar *const *string, const GLint *length);
extern void glCompileShader(GLuint shader);
extern void glGetShaderiv(GLuint shader, GLenum pname, GLint *params);
extern GLuint glCreateProgram(void);
extern void glAttachShader(GLuint program, GLuint shader);
extern void glLinkProgram(GLuint program);
extern void glGetProgramiv(GLuint program, GLenum pname, GLint *params);
extern void glDeleteShader(GLuint shader);
extern void glDeleteProgram(GLuint program);
extern void glGenFramebuffers(GLsizei n, GLuint *ids);
extern void glBindFramebuffer(GLenum target, GLuint framebuffer);
extern void glFramebufferTexture2D(GLenum target, GLenum attachment, GLenum textarget, GLuint texture, GLint level);
extern void glDeleteFramebuffers(GLsizei n, const GLuint *framebuffers);
extern void glGenTextures(GLsizei n, GLuint *textures);
extern void glBindTexture(GLenum target, GLuint texture);
extern void glTexImage2D(GLenum target, GLint level, GLint internalformat, GLsizei width, GLsizei height, GLint border, GLenum format, GLenum type, const void *pixels);
extern void glTexParameteri(GLenum target, GLenum pname, GLint param);
extern void glDeleteTextures(GLsizei n, const GLuint *textures);
extern void glGenVertexArrays(GLsizei n, GLuint *arrays);
extern void glBindVertexArray(GLuint array);
extern void glDeleteVertexArrays(GLsizei n, const GLuint *arrays);
extern void glUseProgram(GLuint program);
extern GLint glGetUniformLocation(GLuint program, const GLchar *name);
extern void glUniform1f(GLint location, float v0);
extern void glUniform2f(GLint location, float v0, float v1);
extern void glUniform1i(GLint location, GLint v0);
extern void glActiveTexture(GLenum texture);
extern void glViewport(GLint x, GLsizei y, GLsizei width, GLsizei height);
extern void glDrawArrays(GLenum mode, GLint first, GLsizei count);

static const char *kFullscreenVert =
    "#version 320 es\n"
    "out vec2 vUv;\n"
    "void main() {\n"
    "    vec2 pos = vec2((gl_VertexID << 1) & 2, gl_VertexID & 2);\n"
    "    vUv = pos;\n"
    "    gl_Position = vec4(pos * 2.0 - 1.0, 0.0, 1.0);\n"
    "}\n";

static const char *kEasuFrag =
    "#version 320 es\n"
    "precision highp float;\n"
    "in vec2 vUv;\n"
    "out vec4 FragColor;\n"
    "uniform sampler2D uTex;\n"
    "uniform vec2 uInvSrcSize;\n"
    "void main() {\n"
    "    vec2 p = vUv / uInvSrcSize;\n"
    "    vec2 f = fract(p - 0.5);\n"
    "    vec2 base = (floor(p - 0.5) + 0.5) * uInvSrcSize;\n"
    "    vec2 w = f * f * (3.0 - 2.0 * f);\n"
    "    vec3 c00 = texture(uTex, base).rgb;\n"
    "    vec3 c10 = texture(uTex, base + vec2(uInvSrcSize.x, 0.0)).rgb;\n"
    "    vec3 c01 = texture(uTex, base + vec2(0.0, uInvSrcSize.y)).rgb;\n"
    "    vec3 c11 = texture(uTex, base + uInvSrcSize).rgb;\n"
    "    vec3 col = mix(mix(c00, c10, w.x), mix(c01, c11, w.x), w.y);\n"
    "    FragColor = vec4(col, 1.0);\n"
    "}\n";

static const char *kRcasFrag =
    "#version 320 es\n"
    "precision highp float;\n"
    "in vec2 vUv;\n"
    "out vec4 FragColor;\n"
    "uniform sampler2D uTex;\n"
    "uniform vec2 uInvDstSize;\n"
    "uniform float uSharpness;\n"
    "void main() {\n"
    "    vec3 c = texture(uTex, vUv).rgb;\n"
    "    vec3 n = texture(uTex, vUv + vec2(0.0, uInvDstSize.y)).rgb;\n"
    "    vec3 s = texture(uTex, vUv - vec2(0.0, uInvDstSize.y)).rgb;\n"
    "    vec3 e = texture(uTex, vUv + vec2(uInvDstSize.x, 0.0)).rgb;\n"
    "    vec3 w = texture(uTex, vUv - vec2(uInvDstSize.x, 0.0)).rgb;\n"
    "    vec3 mn = min(c, min(min(n, s), min(e, w)));\n"
    "    vec3 mx = max(c, max(max(n, s), max(e, w)));\n"
    "    vec3 amp = clamp(min(mn, 2.0 - mx) / max(mx, vec3(1e-4)), 0.0, 1.0);\n"
    "    vec3 weight = -amp * (0.18 * uSharpness);\n"
    "    vec3 res = (c + (n + s + e + w) * weight) / (1.0 + 4.0 * weight);\n"
    "    FragColor = vec4(clamp(res, 0.0, 1.0), 1.0);\n"
    "}\n";

static GLuint compile_program(const char *vert_src, const char *frag_src) {
    GLuint vs = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vs, 1, &vert_src, NULL);
    glCompileShader(vs);
    GLint ok = 0;
    glGetShaderiv(vs, GL_COMPILE_STATUS, &ok);
    if (!ok) { glDeleteShader(vs); return 0; }

    GLuint fs = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fs, 1, &frag_src, NULL);
    glCompileShader(fs);
    glGetShaderiv(fs, GL_COMPILE_STATUS, &ok);
    if (!ok) { glDeleteShader(vs); glDeleteShader(fs); return 0; }

    GLuint prog = glCreateProgram();
    glAttachShader(prog, vs);
    glAttachShader(prog, fs);
    glLinkProgram(prog);
    glDeleteShader(vs);
    glDeleteShader(fs);
    glGetProgramiv(prog, GL_LINK_STATUS, &ok);
    if (!ok) { glDeleteProgram(prog); return 0; }
    return prog;
}

bool lynx_fsr1_init(LynxFsr1State *state) {
    if (!state) return false;
    memset(state, 0, sizeof(*state));
    state->easu_program = compile_program(kFullscreenVert, kEasuFrag);
    state->rcas_program = compile_program(kFullscreenVert, kRcasFrag);
    if (!state->easu_program || !state->rcas_program) {
        lynx_fsr1_destroy(state);
        return false;
    }
    glGenVertexArrays(1, &state->quad_vao);
    glGenFramebuffers(1, &state->intermediate_fbo);
    glGenTextures(1, &state->intermediate_tex);
    state->current_scale = 1.0f;
    state->initialized = true;
    return true;
}

void lynx_fsr1_blit(LynxFsr1State *state,
                    uint32_t src_tex,
                    int render_w, int render_h,
                    int dst_w, int dst_h,
                    float sharpness) {
    if (!state || !state->initialized || src_tex == 0 || render_w <= 0 || render_h <= 0 || dst_w <= 0 || dst_h <= 0) {
        return;
    }

    if (state->cached_width != dst_w || state->cached_height != dst_h) {
        glBindTexture(GL_TEXTURE_2D, state->intermediate_tex);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, dst_w, dst_h, 0, GL_RGBA, GL_HALF_FLOAT, NULL);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glBindFramebuffer(GL_FRAMEBUFFER, state->intermediate_fbo);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, state->intermediate_tex, 0);
        state->cached_width = dst_w;
        state->cached_height = dst_h;
    }

    glBindVertexArray(state->quad_vao);
    glViewport(0, 0, dst_w, dst_h);

    glBindFramebuffer(GL_FRAMEBUFFER, state->intermediate_fbo);
    glUseProgram(state->easu_program);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, src_tex);
    glUniform1i(glGetUniformLocation(state->easu_program, "uTex"), 0);
    glUniform2f(glGetUniformLocation(state->easu_program, "uInvSrcSize"),
                1.0f / (float)render_w, 1.0f / (float)render_h);
    glDrawArrays(GL_TRIANGLES, 0, 3);

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glUseProgram(state->rcas_program);
    glBindTexture(GL_TEXTURE_2D, state->intermediate_tex);
    glUniform1i(glGetUniformLocation(state->rcas_program, "uTex"), 0);
    glUniform2f(glGetUniformLocation(state->rcas_program, "uInvDstSize"),
                1.0f / (float)dst_w, 1.0f / (float)dst_h);
    glUniform1f(glGetUniformLocation(state->rcas_program, "uSharpness"), sharpness);
    glDrawArrays(GL_TRIANGLES, 0, 3);
}

void lynx_fsr1_destroy(LynxFsr1State *state) {
    if (!state) return;
    if (state->easu_program) glDeleteProgram(state->easu_program);
    if (state->rcas_program) glDeleteProgram(state->rcas_program);
    if (state->intermediate_tex) glDeleteTextures(1, &state->intermediate_tex);
    if (state->intermediate_fbo) glDeleteFramebuffers(1, &state->intermediate_fbo);
    if (state->quad_vao) glDeleteVertexArrays(1, &state->quad_vao);
    memset(state, 0, sizeof(*state));
}
