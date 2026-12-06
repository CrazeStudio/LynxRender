/**
 * Created by: artDev
 * Copyright (c) 2025 artDev, SerpentSpirale, CADIndie.
 * For use under LGPL-3.0
 */
#include <GLES3/gl31.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "proc.h"
#include "egl.h"
#include "main.h"

typedef struct {
    GLuint count;
    GLuint instanceCount;
    GLuint firstIndex;
    GLint baseVertex;
    GLuint reservedMustBeZero;
} indirect_pass_t;

// Draw commands are streamed through a ring buffer instead of re-specifying a buffer for every draw.
#define INDIRECT_RING_BYTES (256 * 1024)
#define INDIRECT_BATCH 256

void basevertex_init(context_t* context) {
    basevertex_renderer_t *renderer = &context->basevertex;
    if(context->drawelementsbasevertex != NULL) {
        // Sodium-style renderers issue thousands of base vertex ranges per frame. If the driver can take all of
        // them in one call, that beats a driver call per range.
        const char* extensions = (const char*) es3_functions.glGetString(GL_EXTENSIONS);
        renderer->multiDrawBaseVertex = extensions != NULL
                                        && strstr(extensions, "GL_EXT_multi_draw_arrays") != NULL
                                        && strstr(extensions, "GL_EXT_draw_elements_base_vertex") != NULL
                                        && es3_functions.glMultiDrawElementsBaseVertexEXT != NULL;
        printf("LTW: BaseVertex render calls will use the host driver implementation%s\n",
               renderer->multiDrawBaseVertex ? " (batched with GL_EXT_multi_draw_arrays)" : "");
        return;
    }
    if(!context->es31) {
        printf("LTW: BaseVertex render calls not available: requires OpenGL ES 3.1\n");
        return;
    }
    es3_functions.glGenBuffers(1, &renderer->indirectRenderBuffer);
    GLenum error = es3_functions.glGetError();
    if(error != GL_NO_ERROR) {
        printf("LTW: Failed to initialize indirect buffers: %x\n", error);
        return;
    }
    GLint previous_binding = 0;
    es3_functions.glGetIntegerv(GL_DRAW_INDIRECT_BUFFER_BINDING, &previous_binding);
    es3_functions.glBindBuffer(GL_DRAW_INDIRECT_BUFFER, renderer->indirectRenderBuffer);
    es3_functions.glBufferData(GL_DRAW_INDIRECT_BUFFER, INDIRECT_RING_BYTES, NULL, GL_STREAM_DRAW);
    es3_functions.glBindBuffer(GL_DRAW_INDIRECT_BUFFER, (GLuint) previous_binding);
    renderer->ringOffset = 0;
    renderer->ready = true;
}

GLint type_bytes(GLenum type) {
    switch (type) {
        case GL_UNSIGNED_BYTE: return 1;
        case GL_UNSIGNED_SHORT: return 2;
        case GL_UNSIGNED_INT: return 4;
        default: return -1;
    }
}

static void restore_state(void) {
    es3_functions.glBindBuffer(GL_DRAW_INDIRECT_BUFFER, current_context->bound_buffers[get_buffer_index(GL_DRAW_INDIRECT_BUFFER)]);
}

// Copies `count` commands into the ring buffer and returns their byte offset. GL_DRAW_INDIRECT_BUFFER is left
// bound to the ring buffer; callers must call restore_state() when they are done.
static GLintptr upload_commands(basevertex_renderer_t *renderer, const indirect_pass_t *commands, GLsizei count) {
    GLsizeiptr bytes = (GLsizeiptr) sizeof(indirect_pass_t) * count;
    es3_functions.glBindBuffer(GL_DRAW_INDIRECT_BUFFER, renderer->indirectRenderBuffer);
    if(renderer->ringOffset + bytes > INDIRECT_RING_BYTES) {
        // Orphan the old storage so the GPU can keep reading it while we start over.
        es3_functions.glBufferData(GL_DRAW_INDIRECT_BUFFER, INDIRECT_RING_BYTES, NULL, GL_STREAM_DRAW);
        renderer->ringOffset = 0;
    }
    GLintptr offset = (GLintptr) renderer->ringOffset;
    es3_functions.glBufferSubData(GL_DRAW_INDIRECT_BUFFER, offset, bytes, commands);
    renderer->ringOffset += bytes;
    return offset;
}

static bool warned_no_element_buffer = false;

void glDrawElementsBaseVertex(GLenum mode, GLsizei count, GLenum type, const void *indices, GLint basevertex) {
    if(!current_context) return;
    if(current_context->drawelementsbasevertex != NULL) {
        current_context->drawelementsbasevertex(mode, count, type, indices, basevertex);
        return;
    }
    basevertex_renderer_t *renderer = &current_context->basevertex;
    if(!renderer->ready) return;
    GLint elementbuffer;
    es3_functions.glGetIntegerv(GL_ELEMENT_ARRAY_BUFFER_BINDING, &elementbuffer);
    if(elementbuffer == 0) {
        // I am not bothered enough to implement this.
        if(!warned_no_element_buffer) {
            warned_no_element_buffer = true;
            printf("LTW: Base vertex draws without element buffer are not supported\n");
        }
        return;
    }
    GLint typeBytes = type_bytes(type);
    if(typeBytes <= 0) return;
    uintptr_t indicesPointer = (uintptr_t)indices;
    if(indicesPointer % typeBytes != 0) {
        printf("LTW: misaligned base vertex draw not supported\n");
        return;
    }
    indirect_pass_t indirect_pass;
    indirect_pass.count = count;
    indirect_pass.firstIndex = indicesPointer / typeBytes;
    indirect_pass.baseVertex = basevertex;
    indirect_pass.instanceCount = 1;
    indirect_pass.reservedMustBeZero = 0;
    GLintptr offset = upload_commands(renderer, &indirect_pass, 1);
    es3_functions.glDrawElementsIndirect(mode, type, (const void *)(uintptr_t) offset);
    restore_state();
}

static void flush_batch(basevertex_renderer_t *renderer, GLenum mode, GLenum type, const indirect_pass_t *batch, GLsizei count) {
    GLintptr offset = upload_commands(renderer, batch, count);
    if(current_context->multidraw_indirect) {
        es3_functions.glMultiDrawElementsIndirectEXT(mode, type, (const void *)(uintptr_t) offset, count, 0);
    } else for(GLsizei i = 0; i < count; i++) {
        es3_functions.glDrawElementsIndirect(mode, type, (const void *)(uintptr_t)(offset + (GLintptr) sizeof(indirect_pass_t) * i));
    }
}

void glMultiDrawElementsBaseVertex(GLenum mode,
                                   const GLsizei *count,
                                   GLenum type,
                                   const void * const *indices,
                                   GLsizei drawcount,
                                   const GLint *basevertex) {
    if(!current_context || drawcount <= 0) return;
    if(current_context->drawelementsbasevertex != NULL) {
        if(current_context->basevertex.multiDrawBaseVertex) {
            es3_functions.glMultiDrawElementsBaseVertexEXT(mode, count, type, indices, drawcount, basevertex);
            return;
        }
        for(GLsizei i = 0; i < drawcount; i++) {
            current_context->drawelementsbasevertex(mode, count[i], type, indices[i], basevertex[i]);
        }
        return;
    }
    basevertex_renderer_t *renderer = &current_context->basevertex;
    if(!renderer->ready) return;
    GLint elementbuffer;
    es3_functions.glGetIntegerv(GL_ELEMENT_ARRAY_BUFFER_BINDING, &elementbuffer);
    if(elementbuffer == 0) {
        // I am not bothered enough to implement this.
        if(!warned_no_element_buffer) {
            warned_no_element_buffer = true;
            printf("LTW: Base vertex draws without element buffer are not supported\n");
        }
        return;
    }
    GLint typeBytes = type_bytes(type);
    if(typeBytes <= 0) return;
    // Commands are built in fixed size batches, so the number of draws can't overflow the stack.
    indirect_pass_t batch[INDIRECT_BATCH];
    GLsizei filled = 0;
    for(GLsizei i = 0; i < drawcount; i++) {
        if(count[i] <= 0) continue;
        uintptr_t indicesPointer = (uintptr_t)indices[i];
        if(indicesPointer % typeBytes != 0) {
            printf("LTW: misaligned base vertex draw not supported (draw %i)\n", i);
            continue;
        }
        indirect_pass_t* pass = &batch[filled++];
        pass->count = count[i];
        pass->firstIndex = indicesPointer / typeBytes;
        pass->baseVertex = basevertex[i];
        pass->instanceCount = 1;
        pass->reservedMustBeZero = 0;
        if(filled == INDIRECT_BATCH) {
            flush_batch(renderer, mode, type, batch, filled);
            filled = 0;
        }
    }
    if(filled > 0) flush_batch(renderer, mode, type, batch, filled);
    restore_state();
}
