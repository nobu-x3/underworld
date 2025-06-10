#include "resources.h"
#include "render_platform.h"
#include <cstdio>
#include <logger.h>

namespace renderlib::res {

SDL_GPUShader *load_shader(RenderDevice *device, const char *shader_fullpath, const EShaderStage stage, const u32 format, const u32 sampler_count, const u32 uniform_buffer_count,
						   const u32 storage_buffer_count, const u32 storage_texture_count) {
	SDL_GPUShaderFormat backend_formats = SDL_GetGPUShaderFormats(device);
	const char *entrypoint;
	switch (format) {
	case ShaderFormat::SPIRV:
	case ShaderFormat::MSL:
		entrypoint = "main";
		break;
	case ShaderFormat::DXIL:
		entrypoint = "main0";
		break;
	default:
		SFERROR("Unknown shader format.");
		return nullptr;
	}
	size_t codeSize;
	void *code = SDL_LoadFile(shader_fullpath, &codeSize);
	if (code == NULL) {
		SFERROR("Failed to load shader from disk! %s", shader_fullpath);
		return nullptr;
	}
	defer { SDL_free(code); };
	SDL_GPUShaderCreateInfo shaderInfo = {
		.code_size = codeSize,
		.code = (const u8 *)code,
		.entrypoint = entrypoint,
		.format = format,
		.stage = stage,
		.num_samplers = sampler_count,
		.num_storage_textures = storage_texture_count,
		.num_storage_buffers = storage_buffer_count,
		.num_uniform_buffers = uniform_buffer_count,
	};
	SDL_GPUShader *shader = SDL_CreateGPUShader(device, &shaderInfo);
	if (shader == NULL) {
		SFERROR("Failed to create shader!");
		return NULL;
	}
	return shader;
}

void release_shader(RenderDevice* dvc, Shader* shader) {
    SDL_ReleaseGPUShader(dvc, shader);
}
} // namespace renderlib::res
