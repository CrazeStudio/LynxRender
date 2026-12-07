# OpenLTW plugins and configuration

## Plugin API (version 1)

A plugin is a shared library that includes `ltw/src/main/tinywrapper/ltw_plugin.h` and exports:

```c
uint32_t ltw_plugin_api_version(void);          // optional, defaults to 1
int      ltw_plugin_init(const ltw_api_t *api);  // required, return 0 on success
```

Set `LTW_PLUGINS` to a colon separated list of absolute `.so` paths. Plugins are loaded once when
the renderer loads, in list order. A plugin that is missing the init symbol, needs a newer API version or
returns non-zero from `ltw_plugin_init` is rolled back and skipped; it can never crash the load.

Inside `ltw_plugin_init` a plugin can:

| Call | Purpose |
| --- | --- |
| `api->override_proc(name, fn, &original)` | Replace the function returned from `eglGetProcAddress` / `glXGetProcAddress`. `original` is the previous plugin's override, the renderer's implementation or the host driver's (NULL if none exists, so plugins can add new functions). Overrides chain in load order. |
| `api->add_extension(name)` | Add a name to `GL_EXTENSIONS` / `glGetStringi`. |
| `api->get_caps(&caps)` | Read what the host supports (call it from the render thread, after a context is current). Set `caps.struct_size = sizeof(caps)` first. |
| `api->get_host_proc(name)` | Resolve a function straight from the driver. |
| `api->invalidate_state()` | Call it after changing GL state through `get_host_proc` functions (setting uniforms, switching programs). The renderer caches uniform values and forgets them when you call this. |

Registration is only allowed during `ltw_plugin_init`. The tables are read-only afterwards, so
lookups need no locks.

Limitation: overrides apply to functions resolved through `eglGetProcAddress` / `glXGetProcAddress`.
Code that links the `gl*` symbols directly is not affected.

See `docs/example_plugin.c`.

## Environment variables

| Variable | Default | Effect |
| --- | --- | --- |
| `LTW_PLUGINS` | unset | Plugins to load (see above). |
| `LTW_SHADER_CACHE_DIR` | unset (cache off) | Directory for the converted-shader cache. Created if missing. Delete it after changing other `LTW_*` options. |
| `LTW_UNIFORM_CACHE` | on | Skip `glUniform*` calls that would write the value a uniform already has. Turns itself off for the rest of the run if uniforms are set from a second context or the application uses `glProgramUniform*` / `glProgramBinary`. Set to `0` to disable. |
| `LTW_MULTIDRAW_LOOP` | off | Use a loop of `glDrawElements` calls instead of a copy for `glMultiDrawElements` when `GL_EXT_multi_draw_arrays` is missing. Faster on some GPUs, slower on others; benchmark. |
| `LIBGL_NOERROR` | off | `glGetError` always returns 0 and never touches the driver. Fastest, but hides real errors from mods. |
| `LTW_NEVER_FLUSH_BUFFERS` | on | Prevent explicit buffer flushes. |
| `LTW_COHERENT_DYNAMIC_STORAGE` | on | Force dynamic storage buffers to be coherent. |
| `LTW_HIDE_BUFFER_STORAGE` | off | Do not advertise `GL_ARB_buffer_storage`. |
| `LTW_ENABLE_TIMER_QUERY` | off | Force real timer queries. |
| `LTW_DEBUG` | off | Allow `GL_DEBUG_OUTPUT`. Produces very large logs. |

Indirect multi-draw note: when the driver has no `GL_EXT_multi_draw_indirect`, the renderer emulates
`glMultiDrawElementsIndirect` / `glMultiDrawArraysIndirect` with one indirect draw per command on
OpenGL ES 3.1+. OpenGL ES requires the last field of each command (`baseInstance` on desktop GL)
to be zero.

## Profiling

The fastest way to find what limits a particular device is to record a play session with Perfetto or
`simpleperf` and look at the render thread. Compare `LIBGL_NOERROR=1`, `LTW_SHADER_CACHE_DIR`,
`LTW_UNIFORM_CACHE=0` and `LTW_MULTIDRAW_LOOP=1` one at a time; the best setting differs per GPU driver.
