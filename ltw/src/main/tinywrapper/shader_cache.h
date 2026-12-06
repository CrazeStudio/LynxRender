/**
 * On-disk cache for converted shaders.
 * Enabled by setting LTW_SHADER_CACHE_DIR to a writable directory.
 * For use under LGPL-3.0
 */
#ifndef LTW_SHADER_CACHE_H
#define LTW_SHADER_CACHE_H

#include <GLES3/gl3.h>

/* Returns a malloc'd converted source, or NULL if the cache is disabled or has no valid entry. */
char *shader_cache_load(const char *source, GLenum type, int es_version);

/* Stores `converted` for `source`. Silently does nothing if the cache is disabled. */
void shader_cache_store(const char *source, GLenum type, int es_version, const char *converted);

#endif /* LTW_SHADER_CACHE_H */
