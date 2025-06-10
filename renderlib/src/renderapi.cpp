#include "renderapi.h"
#include "SDL3/SDL_gpu.h"

namespace renderlib::api {
GPUCommandBuffer *begin_cmdbuf(RenderDevice *device) { return SDL_AcquireGPUCommandBuffer(device); }

bool submit_cmdbuf(GPUCommandBuffer *cmdbuf) { return SDL_SubmitGPUCommandBuffer(cmdbuf); }

bool acquire_texture_wait(GPUCommandBuffer *cmdbuf, Window *window, Texture **swapchain_texture, u32 *width, u32 *height) {
	return SDL_WaitAndAcquireGPUSwapchainTexture(cmdbuf, window, swapchain_texture, width, height);
}

void cancel_gpu_command_buffer(GPUCommandBuffer* cmdbuf) {
    SDL_CancelGPUCommandBuffer(cmdbuf);
}

GraphicsPipeline *create_graphics_pipeline(RenderDevice *device, GraphicsPipelineCreateInfo *ci) { return SDL_CreateGPUGraphicsPipeline(device, ci); }

GraphicsPipeline *create_graphics_pipeline(RenderDevice *device, Window *window, Shader *vtx_shader, Shader *pixel_shader, const RasterizerFillMode::TYPE fill_mode) {
	ColorTargetDescription color_target_descriptions[] = {{.format = SDL_GetGPUSwapchainTextureFormat(device, window)}};
	GraphicsPipelineCreateInfo ci = {
		.vertex_shader = vtx_shader,
		.fragment_shader = pixel_shader,
		.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST,
		.target_info =
			{
				.color_target_descriptions = color_target_descriptions,
				.num_color_targets = 1,
			},
	};
	ci.rasterizer_state.fill_mode = (SDL_GPUFillMode)fill_mode;
	return SDL_CreateGPUGraphicsPipeline(device, &ci);
}

void destroy_graphics_pipeline(RenderDevice *device, GraphicsPipeline *pipeline) { SDL_ReleaseGPUGraphicsPipeline(device, pipeline); }

ColorTargetInfo get_color_target_info(Texture *texture, const Color clear_color) {
	SDL_GPUColorTargetInfo color_target_info = {0};
	color_target_info.texture = texture;
	color_target_info.clear_color = (SDL_FColor){0.3f, 0.4f, 0.5f, 1.0f};
	color_target_info.load_op = SDL_GPU_LOADOP_CLEAR;
	color_target_info.store_op = SDL_GPU_STOREOP_STORE;
	return color_target_info;
}

RenderPass *begin_render_pass(GPUCommandBuffer *cmdbuf, const ColorTargetInfo *color_target_info, u32 num_color_targets, const DepthStencilTargetInfo *depth_stencil_target_info) {
	return SDL_BeginGPURenderPass(cmdbuf, color_target_info, num_color_targets, depth_stencil_target_info);
}

void end_render_pass(RenderPass *renderpass) { return SDL_EndGPURenderPass(renderpass); }

void bind_graphics_pipeline(RenderPass *pass, GraphicsPipeline *pipeline) { return SDL_BindGPUGraphicsPipeline(pass, pipeline); }

Viewport create_viewport(f32 x, f32 y, f32 w, f32 h, f32 min_depth, f32 max_depth) { return Viewport{x, y, w, h, min_depth, max_depth}; }

void set_viewport(RenderPass *pass, const Viewport *viewport) { return SDL_SetGPUViewport(pass, viewport); }

void draw_gpu_primitives(RenderPass *pass, u32 num_vertices, u32 num_instances, u32 first_index, u32 first_instance) {
	SDL_DrawGPUPrimitives(pass, num_vertices, num_instances, first_index, first_instance);
}
} // namespace renderlib::api
