# LYNX PC-Core Integration Guide

The `lynx-pc-core` branch adds four modular, phone-safe subsystems under `ltw/src/main/tinywrapper/`:

1. **`lynx_silicon_probe.h` / `.c`** — Probes `Adreno` (including Turnip/Mesa), `Mali`/`Immortalis`, `Xclipse`, and `PowerVR` at GLES startup, unlocking native `MultiDrawIndirect`, `BufferStorage`, `ClipCullDistance`, and compute shaders while applying driver-bug guards (stock Adreno 740, Mali coherent storage) and GPU watchdog draw-batch limits.
2. **`lynx_thermal_guard.h` / `.c`** — Dynamically loads Android's `AThermal` NDK API (`libandroid.so`, safe on API 21+) to step down FSR 1 internal resolution (`1.0x -> 0.85x -> 0.70x`) and shader-compile worker threads if the phone gets hot, plus a `256 MB` cache cap.
3. **`lynx_fsr1.h` / `.c`** — Lightweight GLES 3.20 EASU spatial upscaler + RCAS sharpening pass driven by `lynx_thermal_get_budget()`.
4. **`lynx_shader_pipeline.hpp` / `.cpp`** — Persistent cached desktop-to-GLES shader translation pipeline ready to link against Khronos `glslang` + `SPIRV-Cross`, with a safe GLES 3.20 pass-through fallback on broken shaders.
5. **`lynx_auto_tuner_plugin.c`** — Ready-to-build LTW Plugin API v1 module (`ltw_plugin_init`) that exposes verified hardware extensions dynamically at runtime.

## Quick Wiring Steps

1. Add `lynx_silicon_probe.c`, `lynx_thermal_guard.c`, `lynx_fsr1.c`, and `lynx_shader_pipeline.cpp` to `ltw/src/main/tinywrapper/CMakeLists.txt` (and optionally build `lynx_auto_tuner_plugin.c` as a shared `lynx_tuner` plugin).
2. In `egl.c`:
   - Call `lynx_thermal_init()` on library initialization and `lynx_thermal_shutdown()` on teardown.
   - Call `lynx_probe_device_caps(&g_caps)` after the first `eglMakeCurrent`.
3. Link Khronos `glslang` + `SPIRV-Cross` + `xxHash` inside `ShaderPipeline::translate()` in `lynx_shader_pipeline.cpp` for full `#version 450/460` PC shaderpack support.
