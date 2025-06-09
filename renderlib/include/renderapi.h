#pragma once

#include "defines.h"
#include "platform.h"

namespace renderlib::api {
RENDERAPI GPUCommandBuffer *begin_cmdbuf(RenderDevice *device);
RENDERAPI void end_cmdbuf(GPUCommandBuffer *cmdbuf);
RENDERAPI bool acquire_texture_wait(GPUCommandBuffer *cmdbuf, Window *window, Texture **swapchain_texture, u32 *width, u32 *height);
} // namespace renderapi
