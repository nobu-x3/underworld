module;
#include <SDL3/SDL.h>
#include <SDL3/SDL_gpu.h>

module core;
import :shader;
import :logger;

namespace core::render {

Shader::Shader(SDL_GPUDevice *device, const ShaderInputConfig &config) : m_Device(device) {
	SDL_GPUShaderFormat backend_formats = SDL_GetGPUShaderFormats(device);
	const char *entrypoint;
	switch (config.format) {
	case SDL_GPU_SHADERFORMAT_SPIRV:
	case SDL_GPU_SHADERFORMAT_MSL:
		entrypoint = "main";
		break;
	case SDL_GPU_SHADERFORMAT_DXIL:
		entrypoint = "main0";
		break;
	default:
		Logger::Error("Unknown shader format.");
		return;
	}
	size_t code_size;
	// TODO: do this via temp allocator and our fs, so we don't have to use SDL stuff here and use our allocators
	void *code = SDL_LoadFile(config.shader_fullpath.data(), &code_size);
	if (code == NULL) {
		Logger::Error("Failed to load shader from disk! ", config.shader_fullpath.data());
		return;
	}
	SDL_GPUShaderCreateInfo shader_info = {
		.code_size = code_size,
		.code = reinterpret_cast<const u8 *>(code),
		.entrypoint = entrypoint,
		.format = config.format,
		.stage = static_cast<SDL_GPUShaderStage>(config.stage),
		.num_samplers = config.sampler_count,
		.num_storage_textures = config.storage_buffer_count,
		.num_storage_buffers = config.storage_buffer_count,
		.num_uniform_buffers = config.uniform_buffer_count,
	};
	m_Handle = SDL_CreateGPUShader(device, &shader_info);
	SDL_free(code);
	if (m_Handle == NULL) {
		Logger::Error("Failed to create shader!");
		return;
	}
}

Shader::~Shader() {
	if (m_Handle && m_Device) {
		SDL_ReleaseGPUShader(m_Device, m_Handle);
	}
	m_Handle = nullptr;
	m_Device = nullptr;
}
} // namespace core::render
