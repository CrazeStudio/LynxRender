# Lynx PC-Core Integration Guide

The `lynx-pc-core` branch adds modular, phone-safe performance subsystems under `ltw/src/main/tinywrapper/`:

1. **`lynx_silicon_probe.h` / `.c`** — Probes `Adreno` (including Turnip/Mesa), `Mali`/`Immortalis`, `Xclipse`, and `PowerVR` at GLES startup, unlocking native `MultiDrawIndirect`, `BufferStorage`, `ClipCullDistance`, and compute shaders while applying driver-bug guards (stock Adreno 740, Mali coherent storage) and GPU watchdog draw-batch limits.
2. **`lynx_thermal_guard.h` / `.c`** — Dynamically loads Android's `AThermal` NDK API (`libandroid.so`, safe on API 21+) to step down FSR 1 internal resolution (`1.0x -> 0.85x -> 0.70x`) and shader-compile worker threads if the phone gets hot, plus a `256 MB` cache cap.
3. **`lynx_fsr1.h` / `.c`** — Lightweight GLES 3.20 EASU spatial upscaler + RCAS sharpening pass driven by `lynx_thermal_get_budget()`.
4. **`lynx_shader_pipeline.hpp` / `.cpp`** — Persistent disk-cached desktop-to-GLES shader translation pipeline ready to link against Khronos `glslang` + `SPIRV-Cross`, with a safe GLES 3.20 pass-through fallback on broken shaders.
5. **`lynx_auto_tuner_plugin.c`** — Ready-to-build LTW Plugin API v1 module (`ltw_plugin_api_version` + `ltw_plugin_init` using `ltw_plugin.h`).

## Exact Wiring Steps

### 1. `ltw/src/main/tinywrapper/CMakeLists.txt`
Add the new C/C++ sources to `add_library(ltw SHARED ...)` and link `android` and `dl`:
```cmake
add_library(ltw SHARED ... lynx_silicon_probe.c lynx_thermal_guard.c lynx_fsr1.c lynx_shader_pipeline.cpp)
if(ANDROID)
    target_link_libraries(ltw log android dl)
endif()
```

### 2. `ltw/src/main/tinywrapper/egl.c`
Inside `init_incontext(context_t* tw_context)` (right after `find_esversion(tw_context)`):
```c
lynx_thermal_init();
LynxDeviceCaps lynx_caps;
lynx_probe_device_caps(&lynx_caps);
lynx_log_device_caps(&lynx_caps);
if (!lynx_caps.has_coherent_storage) {
    tw_context->buffer_storage = false;
}
```
And in `build_extension_string(context_t* context)`:
```c
if (lynx_caps.has_clip_cull_distance) {
    add_extra_extension(context, &length, "GL_ARB_clip_distance");
    add_extra_extension(context, &length, "GL_ARB_cull_distance");
}
```
