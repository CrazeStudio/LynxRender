/**
 * Created by: artDev
 * Copyright (c) 2025 artDev, SerpentSpirale, CADIndie.
 * For use under LGPL-3.0
 */

#include <proc.h>
#include <egl.h>
#include <stdint.h>
#include <stdio.h>
#include "basevertex.h"
#include "env.h"

// Draw commands as laid out by GL_DRAW_INDIRECT_BUFFER
typedef struct {
    GLuint count;
    GLuint instanceCount;
    GLuint firstIndex;
    GLint baseVertex;
    GLuint reservedMustBeZero;
} elements_indirect_cmd_t;

typedef struct {
    GLuint count;
    GLuint instanceCount;
    GLuint first;
    GLuint reservedMustBeZero;
} arrays_indirect_cmd_t;

// Number of vertices in one primitive when consecutive draws can be merged without changing the picture, 0 otherwise.
static int merge_unit(GLenum mode) {
    switch (mode) {
        case GL_POINTS: return 1;
        case GL_LINES: return 2;
        case GL_TRIANGLES: return 3;
        default: return 0;
    }
}

static int multidraw_loop = -1;

static bool use_draw_loop(void) {
    if(multidraw_loop < 0) multidraw_loop = env_istrue_d("LTW_MULTIDRAW_LOOP", false) ? 1 : 0;
    return multidraw_loop == 1;
}

void glMultiDrawArrays( GLenum mode, GLint *first, GLsizei *count, GLsizei primcount )
{
    if(!current_context || primcount <= 0) return;
    if(current_context->multi_draw_arrays) {
        es3_functions.glMultiDrawArraysEXT(mode, first, count, primcount);
        return;
    }
    // Without GL_EXT_multi_draw_arrays every range is a separate draw call, so at least merge the ranges
    // that are back to back (merging is only valid for modes made of independent primitives).
    int unit = merge_unit(mode);
    GLint run_first = 0;
    GLsizei run_count = 0;
    bool have_run = false;
    for (GLsizei i = 0; i < primcount; i++) {
        GLsizei c = count[i];
        if(c <= 0) continue;
        if(have_run && unit != 0 && c % unit == 0 && run_count % unit == 0 && first[i] == run_first + run_count) {
            run_count += c;
            continue;
        }
        if(have_run) es3_functions.glDrawArrays(mode, run_first, run_count);
        run_first = first[i];
        run_count = c;
        have_run = true;
    }
    if(have_run) es3_functions.glDrawArrays(mode, run_first, run_count);
}

void glMultiDrawElements( GLenum mode, GLsizei *count, GLenum type, const void * const *indices, GLsizei primcount )
{
    if(!current_context || primcount <= 0) return;
    GLint elementbuffer;
    es3_functions.glGetIntegerv(GL_ELEMENT_ARRAY_BUFFER_BINDING, &elementbuffer);
    if(elementbuffer != 0) {
        if(current_context->multi_draw_arrays) {
            // The driver can do the whole thing, no copies needed.
            es3_functions.glMultiDrawElementsEXT(mode, count, type, indices, primcount);
            return;
        }
        if(use_draw_loop()) {
            for (GLsizei i = 0; i < primcount; i++) {
                if(count[i] > 0) es3_functions.glDrawElements(mode, count[i], type, indices[i]);
            }
            return;
        }
    }
    es3_functions.glBindBuffer(GL_COPY_WRITE_BUFFER, current_context->multidraw_element_buffer);
    GLsizei total = 0, offset = 0, typebytes = type_bytes(type);
    for (GLsizei i = 0; i < primcount; i++) {
        total += count[i];
    }
    es3_functions.glBufferData(GL_COPY_WRITE_BUFFER, total*typebytes, NULL, GL_STREAM_DRAW);
    for (GLsizei i = 0; i < primcount; i++) {
        GLsizei icount = count[i];
        if(icount == 0) continue;
        icount *= typebytes;
        if(elementbuffer != 0) {
            es3_functions.glCopyBufferSubData(GL_ELEMENT_ARRAY_BUFFER, GL_COPY_WRITE_BUFFER, (GLintptr)indices[i], offset, icount);
        }else {
            es3_functions.glBufferSubData(GL_COPY_WRITE_BUFFER, offset, icount, indices[i]);
        }
        offset += icount;
    }
    es3_functions.glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, current_context->multidraw_element_buffer);
    es3_functions.glDrawElements(mode, total, type, 0);
    if(elementbuffer != 0) es3_functions.glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, elementbuffer);

}

void glMultiDrawElementsIndirect(GLenum mode, GLenum type, const void *indirect, GLsizei drawcount, GLsizei stride){
    if(!current_context || drawcount <= 0) return;
    if(current_context->multidraw_indirect) {
        es3_functions.glMultiDrawElementsIndirectEXT(mode, type, indirect, drawcount, stride);
        return;
    }
    if(!current_context->es31) return;
    // Emulation: one indirect draw per command. `indirect` is an offset into the bound GL_DRAW_INDIRECT_BUFFER
    // and a stride of 0 means tightly packed commands.
    uintptr_t base = (uintptr_t) indirect;
    uintptr_t step = stride != 0 ? (uintptr_t) stride : (uintptr_t) sizeof(elements_indirect_cmd_t);
    for (GLsizei i = 0; i < drawcount; i++) {
        es3_functions.glDrawElementsIndirect(mode, type, (const void *)(base + (uintptr_t) i * step));
    }
}

void glMultiDrawArraysIndirect(GLenum mode, const void *indirect, GLsizei drawcount, GLsizei stride) {
    if(!current_context || drawcount <= 0) return;
    if(current_context->multidraw_indirect) {
        es3_functions.glMultiDrawArraysIndirectEXT(mode, indirect, drawcount, stride);
        return;
    }
    if(!current_context->es31 || es3_functions.glDrawArraysIndirect == NULL) return;
    uintptr_t base = (uintptr_t) indirect;
    uintptr_t step = stride != 0 ? (uintptr_t) stride : (uintptr_t) sizeof(arrays_indirect_cmd_t);
    for (GLsizei i = 0; i < drawcount; i++) {
        es3_functions.glDrawArraysIndirect(mode, (const void *)(base + (uintptr_t) i * step));
    }
}
