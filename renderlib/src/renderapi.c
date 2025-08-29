#include "renderapi.h"
#include "SDL3/SDL_gpu.h"
#include "core.h"
#include "memory/sfmemory.h"
#include "render_platform.h"

GPUCommandBuffer *renderapi_begin_cmdbuf(RenderDevice *device) { return SDL_AcquireGPUCommandBuffer(device); }

bool renderapi_submit_cmdbuf(GPUCommandBuffer *cmdbuf) { return SDL_SubmitGPUCommandBuffer(cmdbuf); }

bool renderapi_acquire_texture_wait(GPUCommandBuffer *cmdbuf, RenderWindow *window, Texture **swapchain_texture, u32 *width, u32 *height) {
	return SDL_WaitAndAcquireGPUSwapchainTexture(cmdbuf, window, swapchain_texture, width, height);
}

void renderapi_cancel_gpu_command_buffer(GPUCommandBuffer *cmdbuf) { SDL_CancelGPUCommandBuffer(cmdbuf); }

GraphicsPipeline *renderapi_create_graphics_pipeline(RenderDevice *device, GraphicsPipelineCreateInfo *ci) { return SDL_CreateGPUGraphicsPipeline(device, ci); }

GraphicsPipeline *renderapi_create_graphics_pipeline_helpers(RenderDevice *device, RenderWindow *window, Shader *vtx_shader, Shader *pixel_shader,
															 const enum RasterizerFillMode fill_mode) {
	ColorTargetDescription color_target_descriptions[] = {{.format = SDL_GetGPUSwapchainTextureFormat(device, window),
														   .blend_state = {
															   .enable_blend = true,
															   .color_blend_op = SDL_GPU_BLENDOP_ADD,
															   .alpha_blend_op = SDL_GPU_BLENDOP_ADD,
															   .src_color_blendfactor = SDL_GPU_BLENDFACTOR_SRC_ALPHA,
															   .dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA,
															   .src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_SRC_ALPHA,
															   .dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA,
														   }}};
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

void renderapi_destroy_graphics_pipeline(RenderDevice *device, GraphicsPipeline *pipeline) { SDL_ReleaseGPUGraphicsPipeline(device, pipeline); }

ColorTargetInfo renderapi_get_color_target_info(Texture *texture, const Color clear_color) {
	SDL_GPUColorTargetInfo color_target_info = {0};
	color_target_info.texture = texture;
	color_target_info.clear_color = (SDL_FColor){0.3f, 0.4f, 0.5f, 1.0f};
	color_target_info.load_op = SDL_GPU_LOADOP_CLEAR;
	color_target_info.store_op = SDL_GPU_STOREOP_STORE;
	return color_target_info;
}

RenderPass *renderapi_begin_render_pass(GPUCommandBuffer *cmdbuf, const ColorTargetInfo *color_target_info, u32 num_color_targets,
										const DepthStencilTargetInfo *depth_stencil_target_info) {
	return SDL_BeginGPURenderPass(cmdbuf, color_target_info, num_color_targets, depth_stencil_target_info);
}

void renderapi_end_render_pass(RenderPass *renderpass) { return SDL_EndGPURenderPass(renderpass); }

void renderapi_bind_graphics_pipeline(RenderPass *pass, GraphicsPipeline *pipeline) { return SDL_BindGPUGraphicsPipeline(pass, pipeline); }

void renderapi_bind_gpu_vertex_buffers(RenderPass *pass, i32 first_slot, const GPUBufferBinding *bindings, i32 num_bindings) {
	SDL_BindGPUVertexBuffers(pass, first_slot, bindings, num_bindings);
}

void renderapi_bind_gpu_index_buffer(RenderPass *pass, const GPUBufferBinding *binding, EGPUIndexElementSize index_element_size) {
	SDL_BindGPUIndexBuffer(pass, binding, (SDL_GPUIndexElementSize)index_element_size);
}

void renderapi_bind_vertex_storage_buffer(RenderPass *render_pass, u32 first_slot, GPUBuffer **storage_buffers, u32 num_bindings) {
	SDL_BindGPUVertexStorageBuffers(render_pass, first_slot, storage_buffers, num_bindings);
}

void renderapi_bind_fragment_samplers(RenderPass *render_pass, u32 first_slot, GPUTextureSamplerBinding *texture_sampler_bindings, u32 num_bindings) {
	SDL_BindGPUFragmentSamplers(render_pass, first_slot, texture_sampler_bindings, num_bindings);
}

void renderapi_push_vertex_uniform_data(GPUCommandBuffer *command_buffer, u32 slot_index, const void *data, u32 length) {
	SDL_PushGPUVertexUniformData(command_buffer, slot_index, data, length);
}

void renderapi_push_fragment_uniform_data(GPUCommandBuffer *command_buffer, u32 slot_index, const void *data, u32 length) {
	SDL_PushGPUFragmentUniformData(command_buffer, slot_index, data, length);
}

void renderapi_push_compute_uniform_data(GPUCommandBuffer *command_buffer, u32 slot_index, const void *data, u32 length) {
	SDL_PushGPUComputeUniformData(command_buffer, slot_index, data, length);
}

Viewport renderapi_create_viewport(f32 x, f32 y, f32 w, f32 h, f32 min_depth, f32 max_depth) { return (Viewport){x, y, w, h, min_depth, max_depth}; }

void renderapi_set_viewport(RenderPass *pass, const Viewport *viewport) { return SDL_SetGPUViewport(pass, viewport); }

void renderapi_draw_gpu_primitives(RenderPass *pass, u32 num_vertices, u32 num_instances, u32 first_index, u32 first_instance) {
	SDL_DrawGPUPrimitives(pass, num_vertices, num_instances, first_index, first_instance);
}

void renderapi_draw_indexed_primitives(RenderPass *pass, u32 num_indices, u32 num_instances, u32 first_index, i32 vertex_offset, u32 first_instance) {
	SDL_DrawGPUIndexedPrimitives(pass, num_indices, num_instances, first_index, vertex_offset, first_instance);
}

GPUBuffer *renderapi_create_gpu_buffer(RenderDevice *device, i32 usage, size_t size) {
	SDL_GPUBufferCreateInfo ci = {0};
	ci.size = size;
	ci.usage = usage;
	return SDL_CreateGPUBuffer(device, &ci);
}

void renderapi_release_gpu_buffer(RenderDevice *device, GPUBuffer *buf) { SDL_ReleaseGPUBuffer(device, buf); }

void renderapi_release_gpu_texture(RenderDevice *device, Texture *texture) { SDL_ReleaseGPUTexture(device, texture); }

GPUTransferBuffer *renderapi_create_gpu_transfer_buffer(RenderDevice *device, EGPUTransferBufferUsage usage, size_t size) {
	SDL_GPUTransferBufferCreateInfo ci = {0};
	ci.size = size;
	ci.usage = (SDL_GPUTransferBufferUsage)usage;
	return SDL_CreateGPUTransferBuffer(device, &ci);
}

void renderapi_release_gpu_transfer_buffer(RenderDevice *device, GPUTransferBuffer *buf) {
	if (!buf)
		return;
	SDL_ReleaseGPUTransferBuffer(device, buf);
}

void *renderapi_map_gpu_transfer_buffer(RenderDevice *device, GPUTransferBuffer *transfer_buffer, bool cycle) { return SDL_MapGPUTransferBuffer(device, transfer_buffer, cycle); }

void renderapi_unmap_gpu_transfer_buffer(RenderDevice *device, GPUTransferBuffer *transfer_buffer) { SDL_UnmapGPUTransferBuffer(device, transfer_buffer); }

void renderapi_upload_to_gpu_buffer(GPUCopyPass *copy_pass, const GPUTransferBufferLocation *transfer_buffer_location, const GPUBufferRegion *buffer_region, bool cycle) {
	SDL_UploadToGPUBuffer(copy_pass, transfer_buffer_location, buffer_region, cycle);
}

GPUCopyPass *renderapi_begin_copy_pass(GPUCommandBuffer *cmdbuf) { return SDL_BeginGPUCopyPass(cmdbuf); }

void renderapi_end_copy_pass(GPUCopyPass *copy_pass) { SDL_EndGPUCopyPass(copy_pass); }

bool renderapi_does_window_support_present_mode(RenderDevice *device, RenderWindow *window, EGPUPresentMode mode) {
	return SDL_WindowSupportsGPUPresentMode(device, window, (SDL_GPUPresentMode)mode);
}

bool renderapi_does_window_support_gpu_composition(RenderDevice *device, RenderWindow *window, EGPUSwapchainComposition composition) {
	return SDL_WindowSupportsGPUSwapchainComposition(device, window, (SDL_GPUSwapchainComposition)composition);
}

bool renderapi_set_gpu_swapchain_parameters(RenderDevice *device, RenderWindow *window, EGPUSwapchainComposition composition, EGPUPresentMode present_mode) {
	return SDL_SetGPUSwapchainParameters(device, window, (SDL_GPUSwapchainComposition)composition, (SDL_GPUPresentMode)present_mode);
}

Sampler *renderapi_create_sampler(RenderDevice *device) {
	return SDL_CreateGPUSampler(device, &(SDL_GPUSamplerCreateInfo){.min_filter = SDL_GPU_FILTER_NEAREST,
																	.mag_filter = SDL_GPU_FILTER_NEAREST,
																	.mipmap_mode = SDL_GPU_SAMPLERMIPMAPMODE_NEAREST,
																	.address_mode_u = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE,
																	.address_mode_v = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE,
																	.address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE});
}

void renderapi_release_sampler(RenderDevice *device, Sampler *sampler) { SDL_ReleaseGPUSampler(device, sampler); }

bool renderapi_prepare_gpu_layer_data(RenderDevice *device, Image *img, EGPUTextureFormat format, size_t transform_data_buffer_size, GPULayerData *out_upload_data) {
	SDL_GPUTransferBuffer *texture_transfer_buffer =
		SDL_CreateGPUTransferBuffer(device, &(SDL_GPUTransferBufferCreateInfo){.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD, .size = img->w * img->h * 4});
	if (!texture_transfer_buffer)
		return false;
	defer { renderapi_release_gpu_transfer_buffer(device, texture_transfer_buffer); };
	u8 *texture_transfer_ptr = renderapi_map_gpu_transfer_buffer(device, texture_transfer_buffer, false);
	if (!texture_transfer_ptr)
		return false;
	sfmemcpy(texture_transfer_ptr, img->pixels, img->w * img->h * 4);
	renderapi_unmap_gpu_transfer_buffer(device, texture_transfer_buffer);
	out_upload_data->texture = SDL_CreateGPUTexture(device, &(SDL_GPUTextureCreateInfo){.type = SDL_GPU_TEXTURETYPE_2D,
																						.format = (SDL_GPUTextureFormat)format,
																						.width = img->w,
																						.height = img->h,
																						.layer_count_or_depth = 1,
																						.num_levels = 1,
																						.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER});
	if (!out_upload_data->texture)
		return false;
	out_upload_data->sampler = renderapi_create_sampler(device);
	if (!out_upload_data->sampler) {
		SDL_ReleaseGPUTexture(device, out_upload_data->texture);
		out_upload_data->texture = NULL;
		return false;
	}
	if (transform_data_buffer_size > 0) {
		out_upload_data->transform_transfer_data_buffer = renderapi_create_gpu_transfer_buffer(device, TRANSFERBUFFERUSAGE_UPLOAD, transform_data_buffer_size);
		if (!out_upload_data->transform_transfer_data_buffer) {
			SDL_ReleaseGPUTexture(device, out_upload_data->texture);
			out_upload_data->texture = NULL;
			SDL_ReleaseGPUSampler(device, out_upload_data->sampler);
			out_upload_data->sampler = NULL;
			return false;
		}
		out_upload_data->transform_ro_buffer = renderapi_create_gpu_buffer(device, SDL_GPU_BUFFERUSAGE_GRAPHICS_STORAGE_READ, transform_data_buffer_size);
		if (!out_upload_data->transform_ro_buffer) {
			SDL_ReleaseGPUTexture(device, out_upload_data->texture);
			out_upload_data->texture = NULL;
			SDL_ReleaseGPUSampler(device, out_upload_data->sampler);
			out_upload_data->sampler = NULL;
			renderapi_release_gpu_transfer_buffer(device, out_upload_data->transform_transfer_data_buffer);
			return false;
		}
	}
	SDL_GPUCommandBuffer *upload_cmd_buf = renderapi_begin_cmdbuf(device);
	if (!upload_cmd_buf) {
		SDL_ReleaseGPUTexture(device, out_upload_data->texture);
		out_upload_data->texture = NULL;
		SDL_ReleaseGPUSampler(device, out_upload_data->sampler);
		out_upload_data->sampler = NULL;
		renderapi_release_gpu_transfer_buffer(device, out_upload_data->transform_transfer_data_buffer);
		return false;
	}
	defer { renderapi_submit_cmdbuf(upload_cmd_buf); };
	SDL_GPUCopyPass *copy_pass = renderapi_begin_copy_pass(upload_cmd_buf);
	if (!copy_pass) {
		SDL_ReleaseGPUTexture(device, out_upload_data->texture);
		out_upload_data->texture = NULL;
		SDL_ReleaseGPUSampler(device, out_upload_data->sampler);
		out_upload_data->sampler = NULL;
		renderapi_release_gpu_transfer_buffer(device, out_upload_data->transform_transfer_data_buffer);
		return false;
	}
	defer { renderapi_end_copy_pass(copy_pass); };
	SDL_UploadToGPUTexture(copy_pass,
						   &(SDL_GPUTextureTransferInfo){
							   .transfer_buffer = texture_transfer_buffer, .offset = 0, /* Zeroes out the rest */
						   },
						   &(SDL_GPUTextureRegion){.texture = out_upload_data->texture, .w = img->w, .h = img->h, .d = 1}, false);
	return true;
}

bool renderapi_prepare_transform(RenderDevice *device, size_t transform_data_buffer_size, GPULayerData *out_upload_data) {
	if (transform_data_buffer_size > 0) {
		out_upload_data->transform_transfer_data_buffer = renderapi_create_gpu_transfer_buffer(device, TRANSFERBUFFERUSAGE_UPLOAD, transform_data_buffer_size);
		if (!out_upload_data->transform_transfer_data_buffer) {
			return false;
		}
		out_upload_data->transform_ro_buffer = renderapi_create_gpu_buffer(device, SDL_GPU_BUFFERUSAGE_GRAPHICS_STORAGE_READ, transform_data_buffer_size);
		if (!out_upload_data->transform_ro_buffer) {
			renderapi_release_gpu_transfer_buffer(device, out_upload_data->transform_transfer_data_buffer);
			return false;
		}
	}
	return true;
}

void renderapi_await_idle(RenderDevice *device) { SDL_WaitForGPUIdle(device); }