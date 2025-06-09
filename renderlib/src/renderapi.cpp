#include "renderapi.h"

namespace renderlib::api {
GPUCommandBuffer *begin_cmdbuf(RenderDevice *device) { return SDL_AcquireGPUCommandBuffer(device); }

void end_cmdbuf(GPUCommandBuffer *cmdbuf) { SDL_SubmitGPUCommandBuffer(cmdbuf); }

bool acquire_texture_wait(GPUCommandBuffer *cmdbuf, Window *window, Texture **swapchain_texture, u32 *width, u32 *height) {
	return SDL_WaitAndAcquireGPUSwapchainTexture(cmdbuf, window, swapchain_texture, width, height);
}

} // namespace renderapi