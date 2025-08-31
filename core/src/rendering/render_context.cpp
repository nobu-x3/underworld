module;
#include <SDL3/SDL.h>
#include <SDL3/SDL_gpu.h>
#include <SDL3/SDL_video.h>
#include <cassert>
#include <cstdlib>

module core;
import :render_context;
import :logger;

namespace core::render {
RenderContext::RenderContext(Window *window)
	: m_Window(window->handle()), m_Device(SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV | SDL_GPU_SHADERFORMAT_DXIL | SDL_GPU_SHADERFORMAT_MSL, true, NULL)) {
	assert(window);
	if (!m_Window) {
		Logger::Fatal("Failed to get the window handle");
		std::abort();
	}
	if (!m_Device) {
		Logger::Fatal("Failed to create a GPU device.");
		std::abort();
	}
	if (!SDL_ClaimWindowForGPUDevice(m_Device, m_Window)) {
		Logger::Fatal("Could not claim the window for GPU device.");
		std::abort();
	}
	SDL_GPUPresentMode present_mode = SDL_GPU_PRESENTMODE_VSYNC;
	if (SDL_WindowSupportsGPUPresentMode(m_Device, m_Window, SDL_GPU_PRESENTMODE_IMMEDIATE)) {
		present_mode = SDL_GPU_PRESENTMODE_IMMEDIATE;
	} else if (SDL_WindowSupportsGPUPresentMode(m_Device, m_Window, SDL_GPU_PRESENTMODE_MAILBOX)) {
		present_mode = SDL_GPU_PRESENTMODE_MAILBOX;
	}
	SDL_SetGPUSwapchainParameters(m_Device, m_Window, SDL_GPU_SWAPCHAINCOMPOSITION_SDR, present_mode);
	rebuild_viewport();
}

RenderContext::~RenderContext() {
	if (m_Device) {
		SDL_WaitForGPUIdle(m_Device);
		SDL_ReleaseWindowFromGPUDevice(m_Device, m_Window);
		SDL_DestroyGPUDevice(m_Device);
		m_Device = nullptr;
	}
}

stl::result<> RenderContext::rebuild_viewport() {
	assert(m_Window);
	if (!m_Window) {
		return stl::make_error("Window is unavailable.");
	}
	int w, h;
	if (!SDL_GetWindowSize(m_Window, &w, &h)) {
		return stl::make_error("Failed to retrieve window size.");
	}
	int x, y;
	if (!SDL_GetWindowPosition(m_Window, &x, &y)) {
		return stl::make_error("Failed to retrieve window position.");
	}
	m_Viewport = {static_cast<f32>(x), static_cast<f32>(y), static_cast<f32>(w), static_cast<f32>(h), 0.f, 1.f};
	return stl::result_success();
}

struct CmdBuf {
	SDL_GPUCommandBuffer *cmdbuf{nullptr};
	~CmdBuf() {
		if (cmdbuf) {
			SDL_SubmitGPUCommandBuffer(cmdbuf);
			cmdbuf = nullptr;
		}
	}
	operator SDL_GPUCommandBuffer *() const { return cmdbuf; }
};

struct RenderPass {
	SDL_GPURenderPass *pass;
	~RenderPass() {
		if (pass) {
			SDL_EndGPURenderPass(pass);
			pass = nullptr;
		}
	}
	operator SDL_GPURenderPass *() const { return pass; }
};

stl::result<> RenderContext::draw() {
	assert(m_Device);
	if (!m_Device) {
		return stl::make_error("GPU Device is null.");
	}
	CmdBuf cmdbuf{SDL_AcquireGPUCommandBuffer(m_Device)};
	assert(cmdbuf.cmdbuf);
	if (!cmdbuf.cmdbuf) {
		return stl::make_error("Could not acquire command buffer.");
	}
	SDL_GPUTexture *swapchain_texture{nullptr};
	if (!SDL_WaitAndAcquireGPUSwapchainTexture(cmdbuf, m_Window, &swapchain_texture, nullptr, nullptr)) {
		return stl::make_error("Could not acquire swapchain texture.");
	}
	SDL_GPUColorTargetInfo color_target_info{
		.texture = swapchain_texture, .clear_color = {0.3f, 0.4f, 0.5f, 1.0f}, .load_op = SDL_GPU_LOADOP_CLEAR, .store_op = SDL_GPU_STOREOP_STORE};
	RenderPass pass{SDL_BeginGPURenderPass(cmdbuf, &color_target_info, 1, nullptr)};
	if (!pass.pass) {
		return stl::make_error("Could not begin render pass.");
	}
	SDL_SetGPUViewport(pass, (SDL_GPUViewport *)&m_Viewport);
	return stl::result_success();
}

} // namespace core::render
