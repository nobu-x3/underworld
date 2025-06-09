#include "resources.h"
#include "platform.h"
#include <SDL3_shadercross/SDL_shadercross.h>
#include <cstdio>
#include <logger.h>

namespace renderlib::res {

bool compile_shader(const char *shader_src_fullpath, EShaderStage shader_stage, const char *shader_output_fullpath) {
	bool result = SDL_ShaderCross_Init();
	if (!result) {
		SFERROR("Could not initialize shader compiler");
		return false;
	}
	FILE *f = fopen(shader_output_fullpath, "r");
	if (!f) {
		char msg[512] = "";
		sprintf(msg, "could not find file: %s", shader_src_fullpath);
		SFERROR(msg);
		return false;
	}
	defer { fclose(f); };
	int size = fseek(f, 0, SEEK_END);
	rewind(f);
	char *src = (char *)alloca(sizeof(char) * size);
	fread(src, sizeof(char), size, f);
	SDL_ShaderCross_HLSL_Info hlsl_info = {0};
		hlsl_info.source = src;
		hlsl_info.entrypoint = "main0";
		hlsl_info.include_dir = NULL;
		hlsl_info.defines = NULL;
		hlsl_info.shader_stage = (SDL_ShaderCross_ShaderStage)shader_stage;
		hlsl_info.name = NULL;
		hlsl_info.props = 0;
#if defined(_DEBUG)
	hlsl_info.enable_debug = true;
#else
	hlsl_info.enable_debug = false;
#endif
	size_t buffer_size;
	void *buffer = SDL_ShaderCross_CompileSPIRVFromHLSL(&hlsl_info, &buffer_size);
	defer { SDL_free(buffer); };
	FILE *output_file = fopen(shader_output_fullpath, "w");
	if (!output_file) {
		char msg[512] = "";
		sprintf(msg, "could not open file: %s", shader_output_fullpath);
		SFERROR(msg);
		return false;
	}
	defer { fclose(output_file); };
	fprintf(output_file, "%s", (char *)buffer);
	return true;
}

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

} // namespace renderlib::res