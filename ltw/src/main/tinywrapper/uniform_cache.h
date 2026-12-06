/**
 * Uniform value cache.
 *
 * Games set the same uniforms over and over (every draw, every frame). Every redundant glUniform* call still costs a
 * trip into the driver, so the last value written to each uniform location is remembered per program and identical
 * writes are dropped.
 *
 * It is switched off automatically whenever it could return wrong results: when uniforms are set from more than one
 * context, or when the application uses glProgramUniform* / glProgramBinary. LTW_UNIFORM_CACHE=0 turns it off by hand.
 *
 * For use under LGPL-3.0
 */
#ifndef LTW_UNIFORM_CACHE_H
#define LTW_UNIFORM_CACHE_H

#include <GLES3/gl3.h>

struct uniform_cache;

struct uniform_cache *uniform_cache_create(void);
void uniform_cache_destroy(struct uniform_cache *cache);

/* Forget every cached value of one program (it was relinked, so its uniforms are back to zero). */
void uniform_cache_reset(struct uniform_cache *cache);

/* Permanently stop using the cache, with a reason that is logged once. */
void uniform_cache_disable(const char *reason);

/* Forget every cached value of every program (something changed GL state behind LTW's back). */
void uniform_cache_invalidate_all(void);

/* Implemented in shader_wrapper.c: the cache of a program of the current context, or NULL if it is unknown. */
struct uniform_cache *program_uniform_cache(GLuint program);

#endif /* LTW_UNIFORM_CACHE_H */
