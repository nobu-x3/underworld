#include "resources.h"
#include "SDL3/SDL_oldnames.h"
#include "render_platform.h"
#include <SDL3/SDL_surface.h>
#include <SDL3_image/SDL_image.h>
#include <logger.h>
#include <stdio.h>

SDL_GPUShader *renderapi_load_shader(RenderDevice *device, const char *shader_fullpath, const EShaderStage stage, const u32 format, const u32 sampler_count,
									 const u32 uniform_buffer_count, const u32 storage_buffer_count, const u32 storage_texture_count) {
	SDL_GPUShaderFormat backend_formats = SDL_GetGPUShaderFormats(device);
	const char *entrypoint;
	switch (format) {
	case SHADERFORMAT_SPIRV:
	case SHADERFORMAT_MSL:
		entrypoint = "main";
		break;
	case SHADERFORMAT_DXIL:
		entrypoint = "main0";
		break;
	default:
		SFERROR("Unknown shader format.");
		return NULL;
	}
	size_t codeSize;
	void *code = SDL_LoadFile(shader_fullpath, &codeSize);
	if (code == NULL) {
		SFERROR("Failed to load shader from disk! %s", shader_fullpath);
		return NULL;
	}
	defer { SDL_free(code); };
	SDL_GPUShaderCreateInfo shaderInfo = {
		.code_size = codeSize,
		.code = (const u8 *)code,
		.entrypoint = entrypoint,
		.format = format,
		.stage = (SDL_GPUShaderStage)stage,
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

void renderapi_release_shader(RenderDevice *dvc, Shader *shader) { SDL_ReleaseGPUShader(dvc, shader); }

Image *renderapi_load_image_from_path(const char *path, u32 channels) {
	SDL_Surface *result = IMG_Load(path);
	if (!result) {
		SFERROR("Failed to load image at path %s", path);
		return NULL;
	}
	SDL_PixelFormat format;
	if (channels == 4) {
		format = SDL_PIXELFORMAT_RGBA32;
	} else {
		SFERROR("renderapi_load_image_from_path - Unexpected channel count - %d.", channels);
		SDL_DestroySurface(result);
		return NULL;
	}
	if (result->format != format) {
		SDL_Surface *converted = SDL_ConvertSurface(result, format);
		SDL_DestroySurface(result);
		result = converted;
	}
	return result;
}

Image *renderapi_load_image_from_buffer(char *buffer, u32 size, u32 channels) {
	SDL_IOStream *io = SDL_IOFromMem(buffer, size);
	SDL_Surface *result = IMG_Load_IO(io, 1);
	if (!result) {
		SFERROR("Failed to load image from given buffer");
		return NULL;
	}
	SDL_PixelFormat format;
	if (channels == 4) {
		format = SDL_PIXELFORMAT_RGBA32;
	} else {
		SFERROR("renderapi_load_image_from_buffer - Unexpected channel count - %d.", channels);
		SDL_DestroySurface(result);
		return NULL;
	}
	if (result->format != format) {
		SDL_Surface *converted = SDL_ConvertSurface(result, format);
		SDL_DestroySurface(result);
		result = converted;
	}
	return result;
}

void renderapi_free_image(Image *img) { SDL_DestroySurface(img); }
