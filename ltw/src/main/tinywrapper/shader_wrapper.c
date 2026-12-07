/**
 * Created by: artDev
 * Copyright (c) 2025 artDev, SerpentSpirale, CADIndie.
 * For use under LGPL-3.0
 */

#include "unordered_map/unordered_map.h"
#include "vgpu_shaderconv/shaderconv.h"
#include "glsl_optimizer/src/code/c_wrapper.h"
#include <GLES3/gl3.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "string_utils.h"
#include "egl.h"
#include "proc.h"
#include "shader_cache.h"
#include "uniform_cache.h"

typedef struct {
    GLenum shader_type;
    const GLchar* source;
} shader_info_t;

typedef struct {
    GLuint frag_shader;
    // Fragment shader with the output locations patched in, attached by glLinkProgram (0 if none).
    GLuint patched_shader;
    // Last uniform values written to this program (created on first use, see uniform_cache.c).
    struct uniform_cache* uniform_cache;
    GLchar* colorbindings[MAX_DRAWBUFFERS];
} program_info_t;

struct uniform_cache *program_uniform_cache(GLuint program) {
    if(!current_context) return NULL;
    program_info_t *info = unordered_map_get(current_context->program_map, (void*)program);
    if(info == NULL) return NULL;
    if(info->uniform_cache == NULL) info->uniform_cache = uniform_cache_create();
    return info->uniform_cache;
}

GLuint glCreateProgram(void) {
    if(!current_context) return 0;
    GLuint phys_program = es3_functions.glCreateProgram();
    if(phys_program == 0) return phys_program;
    program_info_t *prog_info = calloc(1, sizeof(program_info_t));
    if(prog_info == NULL) {
        printf("LTWShdrWp: failed to allocate program_info\n");
        abort();
    }
    unordered_map_put(current_context->program_map, (void*)phys_program, prog_info);
    return phys_program;
}

void glDeleteProgram(GLuint program) {
    if(!current_context) return;
    es3_functions.glDeleteProgram(program);
    program_info_t *old_programinfo = unordered_map_remove(current_context->program_map, (void*)program);
    if(old_programinfo == NULL) return;
    if(old_programinfo->uniform_cache != NULL) {
        // The program may still be current (deletion is deferred), so make sure nothing keeps pointing at the cache.
        if(current_context->uniform_cache == old_programinfo->uniform_cache) {
            current_context->uniform_cache = NULL;
            current_context->uniform_cache_program = 0;
        }
        uniform_cache_destroy(old_programinfo->uniform_cache);
    }
    for(GLuint i = 0; i < MAX_DRAWBUFFERS; i++) {
        const GLchar* binding = old_programinfo->colorbindings[i];
        if(binding != NULL) free((void*)binding);
    }
    free(old_programinfo);
}

void glAttachShader( 	GLuint program,
                        GLuint shader) {
    if(!current_context) return;
    es3_functions.glAttachShader(program, shader);
    program_info_t* program_info = unordered_map_get(current_context->program_map, (void*)program);
    shader_info_t* shader_info = unordered_map_get(current_context->shader_map, (void*)shader);
    if(program_info == NULL || shader_info == NULL || shader_info->shader_type != GL_FRAGMENT_SHADER) return;
    program_info->frag_shader = shader;
}

void glBindFragDataLocation( 	GLuint program,
                                GLuint colorNumber,
                                const char * name) {
    if(!current_context) return;
    program_info_t *program_info = unordered_map_get(current_context->program_map, (void*)program);
    if(program_info == NULL || colorNumber >= MAX_DRAWBUFFERS) return;
    // Insert binding name at the specific index
    GLchar** pname = &program_info->colorbindings[colorNumber];
    // Rebinding the same output must not leak the previous name
    if(*pname != NULL) free(*pname);
    if(asprintf(pname, "%s", name) == -1) {
        *pname = NULL;
    }
}

void glGetShaderiv(GLuint shader, GLuint pname, GLint* params) {
    if(!current_context) return;
    shader_info_t* shader_info = unordered_map_get(current_context->shader_map, (void*)shader);
    if(shader_info != NULL && shader_info->shader_type == GL_FRAGMENT_SHADER && pname == GL_COMPILE_STATUS) {
        // HACK: ignore compile results for frag shaders, as some drivers may not compile them without explicit fragouts
        // (which we add at link-time)
        *params = GL_TRUE;
        return;
    }
    es3_functions.glGetShaderiv(shader, pname, params);
}

static void insert_fragout_pos(char* source, int* size, const char* name, GLuint pos) {
    char src_string[256] = { 0 };
    char dst_string[256] = { 0 };
    snprintf(src_string, sizeof(src_string), "/* LTW INSERT LOCATION %s LTW */", name);
    snprintf(dst_string, sizeof(dst_string), "layout(location = %u) ", pos);
    gl4es_inplace_replace_simple(source, size, src_string, dst_string);
}

void glLinkProgram(GLuint program) {
    if(!current_context) return;
    program_info_t* program_info = unordered_map_get(current_context->program_map, (void*)program);
    // Linking resets every uniform of the program to zero, so nothing remembered about it is valid any more.
    if(program_info != NULL && program_info->uniform_cache != NULL) uniform_cache_reset(program_info->uniform_cache);
    if(program_info == NULL || program_info->frag_shader == 0) {
        // Don't have any fragment shader to patch the locations in, fall through.
        goto fallthrough;
    }
    if(program_info->patched_shader != 0) {
        // The program is being relinked and still has our patched shader attached.
        if(unordered_map_get(current_context->shader_map, (void*)program_info->frag_shader) == NULL) {
            // The application already deleted the original shader, so keep the patched one attached.
            goto fallthrough;
        }
        // Put the original back, so that the patch is re-applied from scratch (and never attached twice).
        es3_functions.glDetachShader(program, program_info->patched_shader);
        es3_functions.glAttachShader(program, program_info->frag_shader);
        program_info->patched_shader = 0;
    }
    shader_info_t *shader = unordered_map_get(current_context->shader_map, (void*)program_info->frag_shader);
    if(shader == NULL || shader->source == NULL) {
        printf("LTWShdrWp: failed to patch frag data location due to missing shader info\n");
        goto fallthrough;
    }
    int nsrc_size = (int)(strlen(shader->source) + 1);
    char* new_source = malloc(nsrc_size);
    if(new_source == NULL) goto fallthrough;
    memcpy(new_source, shader->source, nsrc_size);
    bool changesMade = false;
    for(GLuint i = 0; i < MAX_DRAWBUFFERS; i++) {
        const char* colorbind = program_info->colorbindings[i];
        if(colorbind == NULL) continue;
        insert_fragout_pos(new_source, &nsrc_size, colorbind, i);
        changesMade = true;
    }
    if(!changesMade) {
        free(new_source);
        goto fallthrough;
    }
    const GLchar* const_source = (const GLchar*)new_source;
    GLuint patched_shader = es3_functions.glCreateShader(GL_FRAGMENT_SHADER);
    if(patched_shader == 0) {
        free(new_source);
        printf("LTWShdrWp: failed to initialize patched shader\n");
        goto fallthrough;
    }
    es3_functions.glShaderSource(patched_shader, 1, &const_source, NULL);
    es3_functions.glCompileShader(patched_shader);
    GLint compileStatus;
    es3_functions.glGetShaderiv(patched_shader, GL_COMPILE_STATUS, &compileStatus);
    if(compileStatus != GL_TRUE) {
        GLint logSize = 0;
        es3_functions.glGetShaderiv(patched_shader, GL_INFO_LOG_LENGTH, &logSize);
        GLchar* log = logSize > 0 ? malloc((size_t) logSize) : NULL;
        if(log != NULL) {
            es3_functions.glGetShaderInfoLog(patched_shader, logSize, NULL, log);
        }
        printf("LTWShdrWp: failed to compile patched fragment shader, using default. Log:\n\n%s\n\nShader content:\n\n%s\n\n",
               log != NULL ? log : "(no log)", const_source);
        free(log);
        free(new_source);
        es3_functions.glDeleteShader(patched_shader);
        goto fallthrough;
    }
    free(new_source);
    es3_functions.glDetachShader(program, program_info->frag_shader);
    es3_functions.glAttachShader(program, patched_shader);
    program_info->patched_shader = patched_shader;
    es3_functions.glLinkProgram(program);
    // Flagged for deletion, the driver keeps it alive while it is attached to the program.
    es3_functions.glDeleteShader(patched_shader);
    return;
    fallthrough:
    es3_functions.glLinkProgram(program);
}

GLuint glCreateShader(GLenum shaderType) {
    if(!current_context) return 0;
    GLuint phys_shader = es3_functions.glCreateShader(shaderType);
    if(phys_shader == 0) return 0;
    shader_info_t* info_struct = calloc(1, sizeof(shader_info_t));
    if(info_struct == NULL) {
        printf("LTWShdrWp: failed to allocate shader_info\n");
        abort();
    }
    info_struct->shader_type = shaderType;
    unordered_map_put(current_context->shader_map, (void*)phys_shader, info_struct);
    return phys_shader;
}

void glDeleteShader(GLuint shader) {
    if(!current_context) return;
    es3_functions.glDeleteShader(shader);
    shader_info_t * old_shaderinfo = unordered_map_remove(current_context->shader_map, (void*)shader);
    if(old_shaderinfo == NULL) return;
    if(old_shaderinfo->source != NULL) free((void*)old_shaderinfo->source);
    free(old_shaderinfo);
}

// Length of one entry of the glShaderSource string array (a negative or missing length means NUL terminated).
static size_t source_part_length(const GLchar *const*string, const GLint *length, GLsizei index) {
    if(string[index] == NULL) return 0;
    if(length != NULL && length[index] >= 0) return (size_t) length[index];
    return strlen(string[index]);
}

void glShaderSource(GLuint shader, GLsizei count, const GLchar *const*string, const GLint *length) {
    if(!current_context) return;
    shader_info_t* shader_info = unordered_map_get(current_context->shader_map, (void*)shader);
    if(shader_info == NULL) {
        printf("LTWShdrWp: shader_info missing for shader %u\n", shader);
        es3_functions.glShaderSource(shader, count, string, length);
        return;
    }
    if(count <= 0 || string == NULL) {
        es3_functions.glShaderSource(shader, count, string, length);
        return;
    }

    size_t target_length = 0;
    for(GLsizei i = 0; i < count; i++) target_length += source_part_length(string, length, i);
    GLchar* target_string = malloc((target_length + 1) * sizeof(GLchar));
    if(target_string == NULL) {
        es3_functions.glShaderSource(shader, count, string, length);
        return;
    }
    size_t offset = 0;
    for(GLsizei i = 0; i < count; i++) {
        size_t part_length = source_part_length(string, length, i);
        if(part_length != 0) memcpy(&target_string[offset], string[i], part_length);
        offset += part_length;
    }
    target_string[target_length] = 0;

    // Converting and optimizing a shader is by far the most expensive thing done here, so reuse earlier results.
    GLchar* new_source = shader_cache_load(target_string, shader_info->shader_type, current_context->shader_version);
    if(new_source == NULL) {
        new_source = optimize_shader(target_string, shader_info->shader_type, 460, current_context->shader_version);
        if(new_source != NULL) {
            shader_cache_store(target_string, shader_info->shader_type, current_context->shader_version, new_source);
        }
    }

    // The previous source is stale from here on, whatever happens next.
    if(shader_info->source != NULL) {
        free((void*)shader_info->source);
        shader_info->source = NULL;
    }
    if(!new_source) {
        printf("LTWShdrWp: failed to convert&optimize shader %u, passing it through unchanged\n", shader);
        es3_functions.glShaderSource(shader, count, string, length);
    } else {
        shader_info->source = new_source;
        es3_functions.glShaderSource(shader, 1, &shader_info->source, 0);
    }
    free(target_string);
}
