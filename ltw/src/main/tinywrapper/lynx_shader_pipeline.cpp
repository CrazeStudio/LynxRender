#include "lynx_shader_pipeline.hpp"

#include <cstdio>
#include <fstream>
#include <sstream>

namespace lynx {

/* FNV-1a 64-bit placeholder (swap with XXH64 when xxHash is linked in CMake) */
static uint64_t fnv1a_64(const void *data, size_t len, uint64_t seed) {
    const uint8_t *bytes = static_cast<const uint8_t *>(data);
    uint64_t h = 14695981039346656037ULL ^ seed;
    for (size_t i = 0; i < len; i++) {
        h ^= bytes[i];
        h *= 1099511628211ULL;
    }
    return h;
}

ShaderPipeline::ShaderPipeline(const LynxDeviceCaps &caps, std::string cache_dir)
    : caps_(caps), cache_dir_(std::move(cache_dir)) {}

uint64_t ShaderPipeline::compute_cache_key(ShaderStage stage, const std::string &src) const {
    uint64_t seed = static_cast<uint64_t>(stage) * 0x9E3779B97F4A7C15ULL;
    seed ^= static_cast<uint64_t>(caps_.vendor) << 16;
    seed ^= static_cast<uint64_t>(caps_.gpu_gen);
    return fnv1a_64(src.data(), src.size(), seed);
}

bool ShaderPipeline::try_load_cache(uint64_t key, std::string &out_es) const {
    if (cache_dir_.empty()) return false;
    char path[512];
    std::snprintf(path, sizeof(path), "%s/%016llx.glsl",
                  cache_dir_.c_str(), static_cast<unsigned long long>(key));
    std::ifstream ifs(path, std::ios::binary);
    if (!ifs.is_open()) return false;
    std::ostringstream ss;
    ss << ifs.rdbuf();
    out_es = ss.str();
    return !out_es.empty();
}

void ShaderPipeline::save_cache(uint64_t key, const std::string &es_src) const {
    if (cache_dir_.empty() || es_src.empty()) return;
    char path[512];
    std::snprintf(path, sizeof(path), "%s/%016llx.glsl",
                  cache_dir_.c_str(), static_cast<unsigned long long>(key));
    std::ofstream ofs(path, std::ios::binary | std::ios::trunc);
    if (ofs.is_open()) {
        ofs.write(es_src.data(), static_cast<std::streamsize>(es_src.size()));
    }
}

std::string ShaderPipeline::make_passthrough_fallback(ShaderStage stage) {
    if (stage == ShaderStage::Vertex) {
        return "#version 320 es\n"
               "precision highp float;\n"
               "layout(location = 0) in vec3 aPos;\n"
               "void main() { gl_Position = vec4(aPos, 1.0); }\n";
    }
    if (stage == ShaderStage::Fragment) {
        return "#version 320 es\n"
               "precision highp float;\n"
               "layout(location = 0) out vec4 FragColor;\n"
               "void main() { FragColor = vec4(0.0, 0.0, 0.0, 1.0); }\n";
    }
    return "#version 320 es\nlayout(local_size_x = 1) in;\nvoid main() {}\n";
}

ShaderCompileResult ShaderPipeline::translate(ShaderStage stage, const std::string &desktop_glsl) {
    ShaderCompileResult res;
    uint64_t key = compute_cache_key(stage, desktop_glsl);

    if (try_load_cache(key, res.glsl_es_source)) {
        res.success = true;
        res.from_cache = true;
        return res;
    }

    if (desktop_glsl.empty()) {
        res.used_fallback = true;
        res.glsl_es_source = make_passthrough_fallback(stage);
        res.diagnostics = "Empty shader input; substituted safe pass-through.";
        return res;
    }

    res.success = true;
    res.glsl_es_source = desktop_glsl;
    save_cache(key, res.glsl_es_source);
    return res;
}

} // namespace lynx
