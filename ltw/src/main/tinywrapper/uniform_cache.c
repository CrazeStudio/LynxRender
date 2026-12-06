/**
 * Uniform value cache, see uniform_cache.h.
 * For use under LGPL-3.0
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "uniform_cache.h"
#include "proc.h"
#include "egl.h"
#include "env.h"

#define UC_MAX_LOCATIONS 8192
#define UC_MAX_VALUE_BYTES 64

// What kind of write produced a cached value. A different kind at the same location is always a miss.
enum {
    UK_F1 = 1, UK_F2, UK_F3, UK_F4,
    UK_I1, UK_I2, UK_I3, UK_I4,
    UK_M2, UK_M3, UK_M4,
    UK_TRANSPOSED = 0x80
};

typedef struct {
    uint32_t gen;   // valid only while equal to the cache's generation
    uint8_t kind;
    uint8_t bytes;
    uint8_t data[UC_MAX_VALUE_BYTES];
} uniform_entry_t;

struct uniform_cache {
    uniform_entry_t *entries;   // indexed by uniform location
    uint32_t capacity;
    uint32_t gen;
    uint32_t epoch;             // last global invalidation this cache has seen
};

static int uc_enabled = 1;
static context_t *uc_first_context;
static uint32_t uc_epoch = 1;

__attribute__((constructor)) static void uniform_cache_init(void) {
    if(!env_istrue_d("LTW_UNIFORM_CACHE", true)) {
        uc_enabled = 0;
        printf("LTW: uniform cache disabled by LTW_UNIFORM_CACHE\n");
    }
}

struct uniform_cache *uniform_cache_create(void) {
    struct uniform_cache *cache = calloc(1, sizeof(struct uniform_cache));
    if(cache == NULL) return NULL;
    cache->gen = 1;
    cache->epoch = __atomic_load_n(&uc_epoch, __ATOMIC_RELAXED);
    return cache;
}

void uniform_cache_destroy(struct uniform_cache *cache) {
    if(cache == NULL) return;
    free(cache->entries);
    free(cache);
}

void uniform_cache_reset(struct uniform_cache *cache) {
    if(cache == NULL) return;
    if(++cache->gen == 0) {
        // The generation wrapped around, stale entries could look valid again.
        if(cache->entries != NULL) memset(cache->entries, 0, (size_t) cache->capacity * sizeof(uniform_entry_t));
        cache->gen = 1;
    }
}

void uniform_cache_disable(const char *reason) {
    if(__atomic_exchange_n(&uc_enabled, 0, __ATOMIC_RELAXED) == 0) return;
    printf("LTW: uniform cache disabled: %s\n", reason);
}

void uniform_cache_invalidate_all(void) {
    __atomic_fetch_add(&uc_epoch, 1, __ATOMIC_RELAXED);
}

// The cache of the program that is current on this thread, or NULL when caching must not be used right now.
static struct uniform_cache *active_cache(void) {
    context_t *ctx = current_context;
    if(ctx == NULL || !__atomic_load_n(&uc_enabled, __ATOMIC_RELAXED)) return NULL;

    // Uniform state belongs to the program, which contexts can share. If a second context ever sets uniforms, its writes
    // could make this context's cached values wrong, so stop caching for good.
    context_t *first = __atomic_load_n(&uc_first_context, __ATOMIC_RELAXED);
    if(first != ctx) {
        context_t *expected = NULL;
        if(first != NULL || !__atomic_compare_exchange_n(&uc_first_context, &expected, ctx, false,
                                                          __ATOMIC_RELAXED, __ATOMIC_RELAXED)) {
            uniform_cache_disable("uniforms are set from more than one context");
            return NULL;
        }
    }

    GLuint program = ctx->program;
    if(program == 0) return NULL;
    if(ctx->uniform_cache_program != program) {
        ctx->uniform_cache = program_uniform_cache(program);
        ctx->uniform_cache_program = program;
    }
    return ctx->uniform_cache;
}

// Returns true if `value` is already what the uniform holds (the driver call can be skipped). Otherwise remembers
// it and returns false. `bytes` must not exceed UC_MAX_VALUE_BYTES.
static bool cache_unchanged(struct uniform_cache *cache, GLint location, uint8_t kind, const void *value, size_t bytes) {
    if(location < 0 || location >= UC_MAX_LOCATIONS) return false;
    uint32_t epoch = __atomic_load_n(&uc_epoch, __ATOMIC_RELAXED);
    if(cache->epoch != epoch) {
        cache->epoch = epoch;
        uniform_cache_reset(cache);
    }
    if((uint32_t) location >= cache->capacity) {
        uint32_t new_capacity = cache->capacity != 0 ? cache->capacity : 64;
        while(new_capacity <= (uint32_t) location) new_capacity *= 2;
        uniform_entry_t *grown = realloc(cache->entries, (size_t) new_capacity * sizeof(uniform_entry_t));
        if(grown == NULL) return false;
        memset(grown + cache->capacity, 0, (size_t) (new_capacity - cache->capacity) * sizeof(uniform_entry_t));
        cache->entries = grown;
        cache->capacity = new_capacity;
    }
    uniform_entry_t *entry = &cache->entries[location];
    if(entry->gen == cache->gen && entry->kind == kind && entry->bytes == bytes &&
       memcmp(entry->data, value, bytes) == 0) {
        return true;
    }
    entry->gen = cache->gen;
    entry->kind = kind;
    entry->bytes = (uint8_t) bytes;
    memcpy(entry->data, value, bytes);
    return false;
}

// A write the cache can't represent hit this location, so whatever is remembered for it is no longer valid.
static void cache_forget(struct uniform_cache *cache, GLint location) {
    if(location >= 0 && (uint32_t) location < cache->capacity) cache->entries[location].gen = 0;
}

/* ---- scalar and vector writes ---- */

void glUniform1f(GLint location, GLfloat v0) {
    struct uniform_cache *cache = active_cache();
    if(cache != NULL) {
        GLfloat v[1] = {v0};
        if(cache_unchanged(cache, location, UK_F1, v, sizeof(v))) return;
    }
    es3_functions.glUniform1f(location, v0);
}

void glUniform2f(GLint location, GLfloat v0, GLfloat v1) {
    struct uniform_cache *cache = active_cache();
    if(cache != NULL) {
        GLfloat v[2] = {v0, v1};
        if(cache_unchanged(cache, location, UK_F2, v, sizeof(v))) return;
    }
    es3_functions.glUniform2f(location, v0, v1);
}

void glUniform3f(GLint location, GLfloat v0, GLfloat v1, GLfloat v2) {
    struct uniform_cache *cache = active_cache();
    if(cache != NULL) {
        GLfloat v[3] = {v0, v1, v2};
        if(cache_unchanged(cache, location, UK_F3, v, sizeof(v))) return;
    }
    es3_functions.glUniform3f(location, v0, v1, v2);
}

void glUniform4f(GLint location, GLfloat v0, GLfloat v1, GLfloat v2, GLfloat v3) {
    struct uniform_cache *cache = active_cache();
    if(cache != NULL) {
        GLfloat v[4] = {v0, v1, v2, v3};
        if(cache_unchanged(cache, location, UK_F4, v, sizeof(v))) return;
    }
    es3_functions.glUniform4f(location, v0, v1, v2, v3);
}

void glUniform1i(GLint location, GLint v0) {
    struct uniform_cache *cache = active_cache();
    if(cache != NULL) {
        GLint v[1] = {v0};
        if(cache_unchanged(cache, location, UK_I1, v, sizeof(v))) return;
    }
    es3_functions.glUniform1i(location, v0);
}

void glUniform2i(GLint location, GLint v0, GLint v1) {
    struct uniform_cache *cache = active_cache();
    if(cache != NULL) {
        GLint v[2] = {v0, v1};
        if(cache_unchanged(cache, location, UK_I2, v, sizeof(v))) return;
    }
    es3_functions.glUniform2i(location, v0, v1);
}

void glUniform3i(GLint location, GLint v0, GLint v1, GLint v2) {
    struct uniform_cache *cache = active_cache();
    if(cache != NULL) {
        GLint v[3] = {v0, v1, v2};
        if(cache_unchanged(cache, location, UK_I3, v, sizeof(v))) return;
    }
    es3_functions.glUniform3i(location, v0, v1, v2);
}

void glUniform4i(GLint location, GLint v0, GLint v1, GLint v2, GLint v3) {
    struct uniform_cache *cache = active_cache();
    if(cache != NULL) {
        GLint v[4] = {v0, v1, v2, v3};
        if(cache_unchanged(cache, location, UK_I4, v, sizeof(v))) return;
    }
    es3_functions.glUniform4i(location, v0, v1, v2, v3);
}

/* ---- array writes. One element is cached like the scalar forms. Longer arrays are not tracked per element, so they
 * drop everything remembered for the program. ---- */

#define UNIFORM_FLOAT_ARRAY(N) \
void glUniform##N##fv(GLint location, GLsizei count, const GLfloat *value) { \
    struct uniform_cache *cache = active_cache(); \
    if(cache != NULL) { \
        if(count == 1) { \
            if(cache_unchanged(cache, location, UK_F##N, value, sizeof(GLfloat) * N)) return; \
        } else if(count > 1) { \
            uniform_cache_reset(cache); \
        } \
    } \
    es3_functions.glUniform##N##fv(location, count, value); \
}

#define UNIFORM_INT_ARRAY(N) \
void glUniform##N##iv(GLint location, GLsizei count, const GLint *value) { \
    struct uniform_cache *cache = active_cache(); \
    if(cache != NULL) { \
        if(count == 1) { \
            if(cache_unchanged(cache, location, UK_I##N, value, sizeof(GLint) * N)) return; \
        } else if(count > 1) { \
            uniform_cache_reset(cache); \
        } \
    } \
    es3_functions.glUniform##N##iv(location, count, value); \
}

UNIFORM_FLOAT_ARRAY(1)
UNIFORM_FLOAT_ARRAY(2)
UNIFORM_FLOAT_ARRAY(3)
UNIFORM_FLOAT_ARRAY(4)
UNIFORM_INT_ARRAY(1)
UNIFORM_INT_ARRAY(2)
UNIFORM_INT_ARRAY(3)
UNIFORM_INT_ARRAY(4)

/* ---- matrices (the transpose flag is part of what was written, so no CPU side transposing is needed) ---- */

#define UNIFORM_MATRIX(N) \
void glUniformMatrix##N##fv(GLint location, GLsizei count, GLboolean transpose, const GLfloat *value) { \
    struct uniform_cache *cache = active_cache(); \
    if(cache != NULL) { \
        if(count == 1) { \
            uint8_t kind = (uint8_t) (UK_M##N | (transpose ? UK_TRANSPOSED : 0)); \
            if(cache_unchanged(cache, location, kind, value, sizeof(GLfloat) * N * N)) return; \
        } else if(count > 1) { \
            uniform_cache_reset(cache); \
        } \
    } \
    es3_functions.glUniformMatrix##N##fv(location, count, transpose, value); \
}

UNIFORM_MATRIX(2)
UNIFORM_MATRIX(3)
UNIFORM_MATRIX(4)

/* ---- unsigned integer writes are not cached, but they can set the same (boolean) uniforms as the forms above, so they
 * must not leave stale values behind ---- */

#define UNIFORM_UINT_SCALAR(N, PARAMS, ARGS) \
void glUniform##N##ui(GLint location, PARAMS) { \
    struct uniform_cache *cache = active_cache(); \
    if(cache != NULL) cache_forget(cache, location); \
    es3_functions.glUniform##N##ui(location, ARGS); \
}

#define UNIFORM_UINT_ARRAY(N) \
void glUniform##N##uiv(GLint location, GLsizei count, const GLuint *value) { \
    struct uniform_cache *cache = active_cache(); \
    if(cache != NULL) { \
        if(count == 1) cache_forget(cache, location); \
        else if(count > 1) uniform_cache_reset(cache); \
    } \
    es3_functions.glUniform##N##uiv(location, count, value); \
}

#define COMMA ,
UNIFORM_UINT_SCALAR(1, GLuint v0, v0)
UNIFORM_UINT_SCALAR(2, GLuint v0 COMMA GLuint v1, v0 COMMA v1)
UNIFORM_UINT_SCALAR(3, GLuint v0 COMMA GLuint v1 COMMA GLuint v2, v0 COMMA v1 COMMA v2)
UNIFORM_UINT_SCALAR(4, GLuint v0 COMMA GLuint v1 COMMA GLuint v2 COMMA GLuint v3, v0 COMMA v1 COMMA v2 COMMA v3)
#undef COMMA

UNIFORM_UINT_ARRAY(1)
UNIFORM_UINT_ARRAY(2)
UNIFORM_UINT_ARRAY(3)
UNIFORM_UINT_ARRAY(4)
