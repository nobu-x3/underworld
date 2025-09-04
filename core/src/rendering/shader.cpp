module;
#include <SDL3/SDL.h>
#include <SDL3/SDL_gpu.h>
#include <cassert>
#include <filesystem>

module core;
import :shader;
import :logger;

namespace core::render {

Shader::Shader(SDL_GPUDevice *device, SDL_GPUShader *handle) : m_Device(device), m_Handle(handle) {}

Shader::Shader(Shader &&other) noexcept : m_Device(other.m_Device), m_Handle(other.m_Handle) {
	other.m_Device = nullptr;
	other.m_Handle = nullptr;
}

Shader &Shader::operator=(Shader &&other) noexcept {
	m_Device = other.m_Device;
	m_Handle = other.m_Handle;
	other.m_Device = nullptr;
	other.m_Handle = nullptr;
	return *this;
}

stl::result<Shader> Shader::load(SDL_GPUDevice *device, const ShaderInputConfig &config) {
	assert(device);
	if (!device) {
		return stl::make_error<Shader>("Passed device is nullptr.");
	}
	if (!std::filesystem::exists(config.shader_fullpath.data())) {
		char msg[256] = "";
		sprintf(msg, "Shader at given path %s does not exist - ", config.shader_fullpath.data());
		return stl::make_error<Shader>(msg);
	}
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
		return stl::make_error<Shader>("Unknown shader format.");
	}
	size_t code_size;
	// TODO: do this via temp allocator and our fs, so we don't have to use SDL stuff here and use our allocators
	void *code = SDL_LoadFile(config.shader_fullpath.data(), &code_size);
	if (code == NULL) {
		char msg[256] = "";
		sprintf(msg, "Failed to load shader at path %s from disk!", config.shader_fullpath.data());
		return stl::make_error<Shader>(msg);
	}
	SDL_GPUShaderCreateInfo shader_info = {
		.code_size = code_size,
		.code = reinterpret_cast<const u8 *>(code),
		.entrypoint = entrypoint,
		.format = config.format,
		.stage = static_cast<SDL_GPUShaderStage>(config.stage),
		.num_samplers = config.sampler_count,
		.num_storage_textures = config.storage_texture_count,
		.num_storage_buffers = config.storage_buffer_count,
		.num_uniform_buffers = config.uniform_buffer_count,
	};
	auto *handle = SDL_CreateGPUShader(device, &shader_info);
	SDL_free(code);
	if (handle == NULL) {
		return stl::make_error<Shader>("Failed to create shader!");
	}
	Shader shader{device, handle};
	return std::move(shader);
}

Shader::~Shader() {
	if (m_Handle && m_Device) {
		SDL_ReleaseGPUShader(m_Device, m_Handle);
	}
	m_Handle = nullptr;
	m_Device = nullptr;
}
} // namespace core::render
