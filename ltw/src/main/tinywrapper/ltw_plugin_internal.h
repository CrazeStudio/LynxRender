/**
 * Internal declarations for the LTW plugin loader.
 * For use under LGPL-3.0
 */
#ifndef LTW_PLUGIN_INTERNAL_H
#define LTW_PLUGIN_INTERNAL_H

#include <stddef.h>
#include "proc.h"

/* Loads every plugin listed in LTW_PLUGINS, then freezes the registration tables. */
void ltw_plugins_load(void);

/* Returns the newest plugin override for `name`, or NULL. */
eglMustCastToProperFunctionPointerType ltw_plugin_lookup(const char *name);

/* LTW's own resolution (EGL overrides, GL overrides, host driver, stubs), without plugins. */
eglMustCastToProperFunctionPointerType ltw_resolve_base(const char *name);

size_t ltw_plugin_extension_count(void);
const char *ltw_plugin_extension_at(size_t index);

#endif /* LTW_PLUGIN_INTERNAL_H */
