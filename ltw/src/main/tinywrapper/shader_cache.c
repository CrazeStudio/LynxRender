/**
 * On-disk cache for converted shaders.
 *
 * Each entry stores the full original source next to the converted result, so a hash collision can
 * never return the wrong shader. Entries are keyed by the original source, the shader type, the
 * ESSL version, the GPU/driver strings and the LTW build, and are written atomically (temp file +
 * rename), so several processes or threads can share one directory.
 *
 * There is no eviction; delete the directory to clear it (do so after changing LTW_* options).
 *
 * For use under LGPL-3.0
 */
#include <errno.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include "shader_cache.h"
#include "proc.h"

#define CACHE_MAGIC "LTWSC001"
#define CACHE_MAGIC_LEN 8
#define MAX_CACHED_SIZE (8u * 1024u * 1024u)
#define FNV_OFFSET 14695981039346656037ULL
#define FNV_PRIME 1099511628211ULL

static pthread_once_t cache_once = PTHREAD_ONCE_INIT;
static char *cache_dir;
static char cache_salt[512];
static unsigned int tmp_counter;

static uint64_t fnv1a(uint64_t hash, const void *data, size_t length) {
    const unsigned char *bytes = (const unsigned char *) data;
    for(size_t i = 0; i < length; i++) {
        hash ^= bytes[i];
        hash *= FNV_PRIME;
    }
    return hash;
}

static void make_dirs(const char *path) {
    char *copy = strdup(path);
    if(copy == NULL) return;
    for(char *p = copy + 1; *p != 0; p++) {
        if(*p != '/') continue;
        *p = 0;
        mkdir(copy, 0700);
        *p = '/';
    }
    mkdir(copy, 0700);
    free(copy);
}

static void cache_init(void) {
    const char *dir = getenv("LTW_SHADER_CACHE_DIR");
    if(dir == NULL || dir[0] == 0) return;
    make_dirs(dir);
    struct stat st;
    if(stat(dir, &st) != 0 || !S_ISDIR(st.st_mode)) {
        printf("LTW: shader cache directory %s is unusable, cache disabled\n", dir);
        return;
    }
    const char *renderer = (const char *) es3_functions.glGetString(GL_RENDERER);
    const char *version = (const char *) es3_functions.glGetString(GL_VERSION);
    const char *build = ""
#ifdef GIT_HASH
    GIT_HASH
#endif
#ifdef BUILD_DATE
    BUILD_DATE
#endif
    ;
    snprintf(cache_salt, sizeof(cache_salt), "%s|%s|%s",
             renderer != NULL ? renderer : "", version != NULL ? version : "", build);
    cache_dir = strdup(dir);
    if(cache_dir != NULL) printf("LTW: shader cache enabled in %s\n", cache_dir);
}

static bool build_path(char *out, size_t out_size, const char *source, GLenum type, int es_version) {
    uint64_t hash = FNV_OFFSET;
    uint32_t type32 = (uint32_t) type;
    int32_t version32 = (int32_t) es_version;
    hash = fnv1a(hash, CACHE_MAGIC, CACHE_MAGIC_LEN);
    hash = fnv1a(hash, cache_salt, strlen(cache_salt));
    hash = fnv1a(hash, &type32, sizeof(type32));
    hash = fnv1a(hash, &version32, sizeof(version32));
    hash = fnv1a(hash, source, strlen(source));
    int written = snprintf(out, out_size, "%s/%016llx.ltwsc", cache_dir, (unsigned long long) hash);
    return written > 0 && (size_t) written < out_size;
}

char *shader_cache_load(const char *source, GLenum type, int es_version) {
    pthread_once(&cache_once, cache_init);
    if(cache_dir == NULL || source == NULL) return NULL;

    char path[1024];
    char magic[CACHE_MAGIC_LEN];
    uint32_t stored_source_len = 0, converted_len = 0;
    size_t source_len = strlen(source);
    char *stored_source = NULL;
    char *result = NULL;
    FILE *file;

    if(!build_path(path, sizeof(path), source, type, es_version)) return NULL;
    file = fopen(path, "rb");
    if(file == NULL) return NULL;

    if(fread(magic, 1, CACHE_MAGIC_LEN, file) != CACHE_MAGIC_LEN || memcmp(magic, CACHE_MAGIC, CACHE_MAGIC_LEN) != 0) goto done;
    if(fread(&stored_source_len, sizeof(uint32_t), 1, file) != 1) goto done;
    if(fread(&converted_len, sizeof(uint32_t), 1, file) != 1) goto done;
    if(stored_source_len != source_len || converted_len == 0 || converted_len > MAX_CACHED_SIZE) goto done;

    stored_source = malloc(stored_source_len);
    if(stored_source == NULL) goto done;
    if(fread(stored_source, 1, stored_source_len, file) != stored_source_len) goto done;
    if(memcmp(stored_source, source, source_len) != 0) goto done;

    result = malloc((size_t) converted_len + 1);
    if(result == NULL) goto done;
    if(fread(result, 1, converted_len, file) != converted_len) {
        free(result);
        result = NULL;
        goto done;
    }
    result[converted_len] = 0;

done:
    free(stored_source);
    fclose(file);
    return result;
}

void shader_cache_store(const char *source, GLenum type, int es_version, const char *converted) {
    pthread_once(&cache_once, cache_init);
    if(cache_dir == NULL || source == NULL || converted == NULL) return;
    size_t source_len = strlen(source);
    size_t converted_len = strlen(converted);
    if(source_len == 0 || converted_len == 0 || source_len > MAX_CACHED_SIZE || converted_len > MAX_CACHED_SIZE) return;

    char path[1024];
    char tmp_path[1100];
    if(!build_path(path, sizeof(path), source, type, es_version)) return;
    unsigned int counter = __atomic_fetch_add(&tmp_counter, 1, __ATOMIC_RELAXED);
    int written = snprintf(tmp_path, sizeof(tmp_path), "%s.tmp.%d.%u", path, (int) getpid(), counter);
    if(written <= 0 || (size_t) written >= sizeof(tmp_path)) return;

    FILE *file = fopen(tmp_path, "wb");
    if(file == NULL) return;
    uint32_t source_len32 = (uint32_t) source_len;
    uint32_t converted_len32 = (uint32_t) converted_len;
    bool ok = fwrite(CACHE_MAGIC, 1, CACHE_MAGIC_LEN, file) == CACHE_MAGIC_LEN
              && fwrite(&source_len32, sizeof(uint32_t), 1, file) == 1
              && fwrite(&converted_len32, sizeof(uint32_t), 1, file) == 1
              && fwrite(source, 1, source_len, file) == source_len
              && fwrite(converted, 1, converted_len, file) == converted_len;
    if(fclose(file) != 0) ok = false;
    if(!ok || rename(tmp_path, path) != 0) remove(tmp_path);
}
