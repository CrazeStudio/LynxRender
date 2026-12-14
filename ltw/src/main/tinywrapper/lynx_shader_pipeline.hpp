#ifndef LYNX_SHADER_PIPELINE_HPP
#define LYNX_SHADER_PIPELINE_HPP

#include <cstdint>
#include <string>
#include "lynx_silicon_probe.h"

namespace lynx {

enum class ShaderStage {
    Vertex = 0,
    Fragment = 1,
    Compute = 2,
    Geometry = 3
};

struct ShaderCompileResult {
    bool success = false;
    bool used_fallback = false;
    bool from_cache = false;
    std::string glsl_es_source;
    std::string diagnostics;
};

class ShaderPipeline {
public:
    ShaderPipeline(const LynxDeviceCaps &caps, std::string cache_dir);

    /*
     * Translates desktop GLSL (120..460) -> SPIR-V (glslang) -> GLSL ES 3.20 (SPIRV-Cross).
     * Checks persistent xxHash disk cache first; falls back to safe pass-through on broken
     * experimental shaders so the JVM never aborts.
     */
    ShaderCompileResult translate(ShaderStage stage, const std::string &desktop_glsl);

private:
    uint64_t compute_cache_key(ShaderStage stage, const std::string &src) const;
    bool try_load_cache(uint64_t key, std::string &out_es) const;
    void save_cache(uint64_t key, const std::string &es_src) const;
    static std::string make_passthrough_fallback(ShaderStage stage);

    LynxDeviceCaps caps_;
    std::string cache_dir_;
};

} // namespace lynx

#endif // LYNX_SHADER_PIPELINE_HPP
