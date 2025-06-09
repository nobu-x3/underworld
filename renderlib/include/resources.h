#pragma once

#include "defines.h"
#include "platform.h"

namespace renderlib::res {
namespace ShaderFormat {
constexpr u32 SPIRV = (1u << 1);
constexpr u32 DXBC = (1u << 2);
constexpr u32 DXIL = (1u << 3);
constexpr u32 MSL = (1u << 4);
constexpr u32 METALLIB = (1u << 5);
} // namespace ShaderFormat

RENDERAPI bool compile_shader(const char *shader_src_fullpath, EShaderStage shader_stage, const char *shader_output_fullpath);

RENDERAPI Shader *load_shader(RenderDevice *device, const char *shader_filename, const EShaderStage stage, const u32 shader_format, const u32 sampler_count, const u32 uniform_buffer_count, const u32 storage_buffer_count,
				   const u32 storage_texture_count);
} // namespace renderlib::res