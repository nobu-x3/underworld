module;
#include <SDL3/SDL.h>
#include <SDL3/SDL_gpu.h>
#include <cassert>
#include <cstdlib>

module core;
import :render_context;
import :logger;

namespace render {
RenderContext::RenderContext(Window *window)
	: m_Window(window->handle()), m_Device(SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV | SDL_GPU_SHADERFORMAT_DXIL | SDL_GPU_SHADERFORMAT_MSL, true, NULL)) {
	assert(window);
	if (!m_Window) {
		Logger::Fatal("Failed to get the window handle");
		exit(1);
	}
	if (!m_Device) {
		Logger::Fatal("Failed to create a GPU device.");
		exit(1);
	}
	if (!SDL_ClaimWindowForGPUDevice(m_Device, m_Window)) {
		Logger::Fatal("Could not claim the window for GPU device.");
		exit(1);
	}
	SDL_GPUPresentMode present_mode = SDL_GPU_PRESENTMODE_VSYNC;
	if (SDL_WindowSupportsGPUPresentMode(m_Device, m_Window, SDL_GPU_PRESENTMODE_IMMEDIATE)) {
		present_mode = SDL_GPU_PRESENTMODE_IMMEDIATE;
	} else if (SDL_WindowSupportsGPUPresentMode(m_Device, m_Window, SDL_GPU_PRESENTMODE_MAILBOX)) {
		present_mode = SDL_GPU_PRESENTMODE_MAILBOX;
	}
	SDL_SetGPUSwapchainParameters(m_Device, m_Window, SDL_GPU_SWAPCHAINCOMPOSITION_SDR, present_mode);
}

RenderContext::~RenderContext() {
	if (m_Device) {
		SDL_ReleaseWindowFromGPUDevice(m_Device, m_Window);
		SDL_WaitForGPUIdle(m_Device);
		SDL_DestroyGPUDevice(m_Device);
		m_Device = nullptr;
	}
}

} // namespace render