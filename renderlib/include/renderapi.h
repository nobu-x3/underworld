#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include "defines.h"
#include "render_platform.h"

enum RasterizerFillMode { RASTERIZER_FILL_MODE_FILL, RASTERIZER_FILL_MODE_LINE };

/**
 * @brief Acquire a command buffer.
 * This command buffer is managed by the implementation and should not be freed by the user. The command buffer may only be used on the thread it was acquired on. The command
 * buffer should be submitted on the thread it was acquired on. It is valid to acquire multiple command buffers on the same thread at once. In fact a common design pattern is to
 * acquire two command buffers per frame where one is dedicated to render and compute passes and the other is dedicated to copy passes and other preparatory work such as generating
 * mipmaps. Interleaving commands between the two command buffers reduces the total amount of passes overall which improves rendering performance.
 * @param device Device a GPU context.
 * @returns A command buffer, or NULL on failure;
 * */
RENDERAPI GPUCommandBuffer *renderapi_begin_cmdbuf(RenderDevice *device);

/**
 * @brief Submits a command buffer so its commands can be processed on the GPU.
 * It is invalid to use the command buffer after this is called.
 * This must be called from the thread the command buffer was acquired on.
 * All commands in the submission are guaranteed to begin executing before any command in a subsequent submission begins executing.
 * @param cmdbuf A command buffer.
 * @returns True on success, false on failure;
 * */
RENDERAPI bool renderapi_submit_cmdbuf(GPUCommandBuffer *cmdbuf);

/**
 * @brief Blocks the thread until a swapchain texture is available to be acquired, and then acquires it.
 * When a swapchain texture is acquired on a command buffer, it will automatically be submitted for presentation when the command buffer is submitted. The swapchain texture should
 * only be referenced by the command buffer used to acquire it. It is an error to call cancel_gpu_command_buffer() after a swapchain texture is acquired. This function can fill
 * the swapchain texture handle with NULL in certain cases, for example if the window is minimized. This is not an error. You should always make sure to check whether the pointer
 * is NULL before actually using it. The swapchain texture is managed by the implementation and must not be freed by the user. You MUST NOT call this function from any thread other
 * than the one that created the window. The swapchain texture is write-only and cannot be used as a sampler or for another reading operation.
 * @param cmdbuf a command buffer.
 * @param window A window that has been claimed.
 * @param swapchain_texture A pointer filled in with a swapchain texture handle.
 * @param width A pointer filled in with the swapchain texture width, may be NULL.
 * @param height A pointer filled in with the swapchain texture height, may be NULL.
 * @returns True on success, false on error.
 * @threadsafety This function should only be called from the thread that created the window.
 * */
RENDERAPI bool renderapi_acquire_texture_wait(GPUCommandBuffer *cmdbuf, RenderWindow *window, Texture **swapchain_texture, u32 *width, u32 *height);

/**
 * @brief Cancels a command buffer. None of the enqueued commands are executed.
 * It is an error to call this function after a swapchain texture has been acquired.
 * This must be called from the thread the command buffer was acquired on.
 * You must not reference the command buffer after calling this function.
 * @param cmdbuf A command buffer.
 * @returns true on success, false on error.
 * */
RENDERAPI void renderapi_cancel_gpu_command_buffer(GPUCommandBuffer *cmdbuf);

/**
 * @brief Creates a pipeline object to be used in a graphics workflow.
 * @param device A GPU Context.
 * @param ci A struct describing the state of the graphics pipeline to create.
 * @returns a graphics pipeline object on success, or NULL on failure.
 * */
RENDERAPI GraphicsPipeline *renderapi_create_graphics_pipeline(RenderDevice *device, GraphicsPipelineCreateInfo *ci);

/**
 * @brief Creates a pipeline object to be used in a graphics workflow with some helpers. The additional parameters are used to create GraphicsPipelineCreateInfo.
 * */
RENDERAPI GraphicsPipeline *renderapi_create_graphics_pipeline_helpers(RenderDevice *device, RenderWindow *window, Shader *vtx_shader, Shader *pixel_shader,
																	   const enum RasterizerFillMode fill_mode);

/**
 * @brief Frees the given graphics pipeline as soon as it is safe to do so.
 * You must not reference the graphics pipeline after calling this function.
 * @param device A GPU context.
 * @param pipeline A graphics pipeline to be destroyed.
 * */
RENDERAPI void renderapi_destroy_graphics_pipeline(RenderDevice *device, GraphicsPipeline *pipeline);

/**
 * @brief Creates a color target info (used by begin_render_pass) with sensible defaults.
 * @param texture Texture that will be used as color target.
 * @param clear_color The color that will be applied to texture to clear it.
 * @returns A struct that can be used by begin_render_pass.
 */
RENDERAPI ColorTargetInfo renderapi_get_color_target_info(Texture *texture, const Color clear_color);

/**
 * @brief Begins a render pass on a command buffer.
 * A render pass consists of a set of texture subresources (or depth slices in the 3D texture case) which will be rendered to during the render pass,
 * along with corresponding clear values and load/store operations. All operations related to graphics pipelines must take place inside of a render pass. A default viewport and
 * scissor state are automatically set when this is called. You cannot begin another render pass, or begin a compute pass or copy pass until you have ended the render pass.
 * @param cmdbuf A command buffer.
 * @param color_target_info An array of texture subresources with corresponding clear values and load/store ops.
 * @param num_color_targets The number of color targets in the color_target_infos array.
 * @param depth_stencil_target_info A texture subresource with corresponding clear value and load/store ops, may be NULL.
 * @returns A render pass handle.
 */
RENDERAPI RenderPass *renderapi_begin_render_pass(GPUCommandBuffer *cmdbuf, const ColorTargetInfo *color_target_info, u32 num_color_targets,
												  const DepthStencilTargetInfo *depth_stencil_target_info);

/**
 * @brief Ends the given render pass.
 * All bound graphics state on the render pass command buffer is unset. The render pass handle is now invalid.
 * @param renderpass A render pass handle.
 */
RENDERAPI void renderapi_end_render_pass(RenderPass *renderpass);

/**
 * @brief Binds a graphics pipeline on a render pass to be used in rendering.
 * A graphics pipeline must be bound before making any draw calls.
 * @param pass A render pass handle.
 * @param pipeline The graphics pipeline to bind.
 */
RENDERAPI void renderapi_bind_graphics_pipeline(RenderPass *pass, GraphicsPipeline *pipeline);

/**
 * @brief Binds vertex buffers on a command buffer for use with subsequent draw calls.
 * @param pass A render pass handle.
 * @param first_slot The vertex buffer slot to begin binding from.
 * @param bindings An array of SDL_GPUBufferBinding structs containing vertex buffers and offset values.
 * @param num_bindings The number of bindings in the bindings array.
 */
RENDERAPI void renderapi_bind_gpu_vertex_buffers(RenderPass *pass, i32 first_slot, const GPUBufferBinding *bindings, i32 num_bindings);

/**
 * @brief Binds an index buffer on a command buffer for use with subsequent draw calls.
 * @param pass A render pass handle.
 * @param binding A pointer to a struct containing an index buffer and offset.
 * @param index_element_size Whether the index values in the buffer are 16- or 32-bit.
 */
RENDERAPI void renderapi_bind_gpu_index_buffer(RenderPass *pass, const GPUBufferBinding *binding, EGPUIndexElementSize index_element_size);

/**
 * @brief Binds storage buffers for use on the vertex shader.
 * These buffers must have been created with SDL_GPU_BUFFERUSAGE_GRAPHICS_STORAGE_READ.
 * @param render_pass a render pass handle.
 * @param first_slot the vertex storage buffer slot to begin binding from.
 * @param storage_buffers an array of buffers.
 * @param num_bindings the number of buffers to bind from the array.
 */
RENDERAPI void renderapi_bind_vertex_storage_buffer(RenderPass *render_pass, u32 first_slot, GPUBuffer **storage_buffers, u32 num_bindings);

/**
 * @brief Binds texture-sampler pairs for use on the fragment shader.
 * The textures must have been created with SDL_GPU_TEXTUREUSAGE_SAMPLER.
 * @param render_pass a render pass handle.
 * @param first_slot the fragment sampler slot to begin binding from.
 * @param texture_sampler_bindings an array of texture-sampler binding structs.
 * @param num_bindings the number of texture-sampler pairs to bind from the array.
 */
RENDERAPI void renderapi_bind_fragment_samplers(RenderPass *render_pass, u32 first_slot, GPUTextureSamplerBinding *texture_sampler_bindings, u32 num_bindings);

/**
 * @brief Pushes data to a vertex uniform slot on the command buffer.
 * Subsequent draw calls will use this uniform data.
 * The data being pushed must respect std140 layout conventions. In practical terms this means you must ensure that vec3 and vec4 fields are 16-byte aligned.
 * @param command_buffer a command buffer.
 * @param slot_index the vertex uniform slot to push data to.
 * @param data client data to write.
 * @param length the length of the data to write.
 */
RENDERAPI void renderapi_push_vertex_uniform_data(GPUCommandBuffer *command_buffer, u32 slot_index, const void *data, u32 length);

/**
 * @brief Pushes data to a fragment uniform slot on the command buffer.
 * Subsequent draw calls will use this uniform data.
 * The data being pushed must respect std140 layout conventions. In practical terms this means you must ensure that vec3 and vec4 fields are 16-byte aligned.
 * @param command_buffer a command buffer.
 * @param slot_index the vertex uniform slot to push data to.
 * @param data client data to write.
 * @param length the length of the data to write.
 */
RENDERAPI void renderapi_push_fragment_uniform_data(GPUCommandBuffer *command_buffer, u32 slot_index, const void *data, u32 length);

/**
 * @brief Pushes data to a compute uniform slot on the command buffer.
 * Subsequent draw calls will use this uniform data.
 * The data being pushed must respect std140 layout conventions. In practical terms this means you must ensure that vec3 and vec4 fields are 16-byte aligned.
 * @param command_buffer a command buffer.
 * @param slot_index the vertex uniform slot to push data to.
 * @param data client data to write.
 * @param length the length of the data to write.
 */
RENDERAPI void renderapi_push_compute_uniform_data(GPUCommandBuffer *command_buffer, u32 slot_index, const void *data, u32 length);

/**
 * @brief Viewport constructor.
 * @param x The left offset of the viewport.
 * @param y The top offset of the viewport.
 * @param w The width of the viewport.
 * @param h The height of the viewport.
 * @param min_depth The minimum depth of the viewport.
 * @param max_depth The maximum depth of the viewport.
 * @returns Appropriately sized viewport.
 */
RENDERAPI Viewport renderapi_create_viewport(f32 x, f32 y, f32 w, f32 h, f32 min_depth, f32 max_depth);

/**
 * @brief Sets the render pass' viewport
 * @param pass A render pass handle.
 * @param viewport The viewport to set.
 */
RENDERAPI void renderapi_set_viewport(RenderPass *pass, const Viewport *viewport);

/**
 * @brief Draws data using bound graphics state.
 *  You must not call this function before binding a graphics pipeline.
 *  Note that the `first_vertex` and `first_instance` parameters are NOT compatible with built-in vertex/instance ID variables in shaders (for example, SV_VertexID); GPU APIs and
 * shader languages do not define these built-in variables consistently, so if your shader depends on them, the only way to keep behavior consistent and portable is to always pass
 * 0 for the correlating parameter in the draw calls.
 * @param pass A render pass handle.
 * @param num_vertices The number of vertices to draw.
 * @param num_instances The number of instances that will be drawn.
 * @param first_index The index of the first vertex to draw.
 * @param first_instance The ID of the first instance to draw.
 */
RENDERAPI void renderapi_draw_gpu_primitives(RenderPass *pass, u32 num_vertices, u32 num_instances, u32 first_index, u32 first_instance);

/**
 * @brief Draws data using bound graphics state with an index buffer and instancing enabled.
 * You must not call this function before binding a graphics pipeline.
 * Note that the first_vertex and first_instance parameters are NOT compatible with built-in vertex/instance ID variables in shaders (for example, SV_VertexID); GPU APIs and shader
 * languages do not define these built-in variables consistently, so if your shader depends on them, the only way to keep behavior consistent and portable is to always pass 0 for
 * the correlating parameter in the draw calls.
 * @param pass A render pass handle.
 * @param num_indices The number of indices to draw per instance.
 * @param num_instances The number of instances to draw.
 * @param first_index The starting index within the index buffer.
 * @param vertex_offset Value added to vertex index before indexing into the vertex buffer.
 * @param first_instance The ID of the first instance to draw.
 */
RENDERAPI void renderapi_draw_indexed_primitives(RenderPass *pass, u32 num_indices, u32 num_instances, u32 first_index, i32 vertex_offset, u32 first_instance);

/**
 * @brief: Creates a buffer object to be used in graphics or compute workflows.
 * The contents of this buffer are undefined until data is written to the buffer.
 * Note that certain combinations of usage flags are invalid. For example, a buffer cannot have both the VERTEX and INDEX flags.
 * If you use a STORAGE flag, the data in the buffer must respect std140 layout conventions. In practical terms this means you must ensure that vec3 and vec4 fields are 16-byte
 * aligned. For better understanding of underlying concepts and memory management with SDL GPU API, you may refer [this blog
 * post](https://moonside.games/posts/sdl-gpu-concepts-cycling/) . There are optional properties that can be provided through props. These are the supported properties:
 * @param device A GPU Context.
 * @param usage The way the buffer will be used (BUFFERUSAGE_* defines).
 * @param size The amount of memory that will be allocated for the buffer.
 * @returns a buffer object on success, or NULL on failure.
 */
RENDERAPI GPUBuffer *renderapi_create_gpu_buffer(RenderDevice *device, i32 usage, size_t size);

/**
 * @brief Frees the given buffer as soon as it is safe to do so.
 * You must not reference the buffer after calling this function.
 * @param device a GPU context.
 * @param buf a buffer to be destroyed.
 */
RENDERAPI void renderapi_release_gpu_buffer(RenderDevice *device, GPUBuffer *buf);

/**
 * @brief Frees the given texture as soon as it is safe to do so.
 * You must not reference the texture after calling this function.
 * @param device a GPU context.
 * @param texture a texture to be destroyed.
 */
RENDERAPI void renderapi_release_gpu_texture(RenderDevice *device, Texture *texture);

/**
 * @brief Creates a transfer buffer to be used when uploading to or downloading from graphics resources.
 * Download buffers can be particularly expensive to create, so it is good practice to reuse them if data will be downloaded regularly.
 * There are optional properties that can be provided through props. These are the supported properties:
 * @param device A GPU Context.
 * @param usage What the buffer will be used for
 * @param size The amount of memory that will be allocated for the buffer.
 * \returns a transfer buffer on success, or NULL on failure.
 */
RENDERAPI GPUTransferBuffer *renderapi_create_gpu_transfer_buffer(RenderDevice *device, EGPUTransferBufferUsage usage, size_t size);

/**
 * @brief Frees the given transfer buffer as soon as it is safe to do so.
 * You must not reference the transfer buffer after calling this function.
 * @param device a GPU context.
 * @param transfer_buffer a transfer buffer to be destroyed.
 */
RENDERAPI void renderapi_release_gpu_transfer_buffer(RenderDevice *device, GPUTransferBuffer *buf);

/**
 * @brief Maps a transfer buffer into application address space.
 * You must unmap the transfer buffer before encoding upload commands. The memory is owned by the graphics driver - do NOT call free it with memfree or any other core function on
 * the returned pointer.
 * @param device A GPU context.
 * @param transfer_buffer A transfer buffer.
 * @param cycle If true, cycles the transfer buffer if it is already bound.
 * @returns the address of the mapped transfer buffer memory, or NULL on failure.
 */
RENDERAPI void *renderapi_map_gpu_transfer_buffer(RenderDevice *device, GPUTransferBuffer *transfer_buffer, bool cycle);

/**
 * @brief Unmaps a previously mapped transfer buffer.
 * @param device a GPU context.
 * @param transfer_buffer a previously mapped transfer buffer.
 */
RENDERAPI void renderapi_unmap_gpu_transfer_buffer(RenderDevice *device, GPUTransferBuffer *transfer_buffer);

/**
 * @brief Uploads data from a transfer buffer to a buffer.
 * The upload occurs on the GPU timeline. You may assume that the upload has finished in subsequent commands.
 * @param copy_pass a copy pass handle.
 * @param source the source transfer buffer with offset.
 * @param destination the destination buffer with offset and size.
 * @param cycle if true, cycles the buffer if it is already bound, otherwise overwrites the data.
 */
RENDERAPI void renderapi_upload_to_gpu_buffer(GPUCopyPass *copy_pass, const GPUTransferBufferLocation *transfer_buffer_location, const GPUBufferRegion *buffer_region, bool cycle);

/**
 * @brief Begins a copy pass on a command buffer.
 * All operations related to copying to or from buffers or textures take place inside a copy pass. You must not begin another copy pass, or a render pass or compute pass before
 * ending the copy pass.
 * @param command_buffer a command buffer.
 * @returns a copy pass handle.
 */
RENDERAPI GPUCopyPass *renderapi_begin_copy_pass(GPUCommandBuffer *cmdbuf);

/**
 * @brief Ends the current copy pass.
 * @param copy_pass a copy pass handle.
 */
RENDERAPI void renderapi_end_copy_pass(GPUCopyPass *copy_pass);

/**
 * @brief Determines whether a presentation mode is supported by the window.
 * The window must be claimed before calling this function.
 * @param device A GPU context.
 * @param window An SDL_Window.
 * @param mode The presentation mode to check.
 * @returns true if supported, false if unsupported.
 */
RENDERAPI bool renderapi_does_window_support_present_mode(RenderDevice *device, RenderWindow *window, EGPUPresentMode mode);

/**
 * @brief Determines whether a swapchain composition is supported by the window.
 * The window must be claimed before calling this function.
 * @param device a GPU context.
 * @param window an SDL_Window.
 * @param swapchain_composition the swapchain composition to check.
 * @returns true if supported, false if unsupported.
 */
RENDERAPI bool renderapi_does_window_support_gpu_composition(RenderDevice *device, RenderWindow *window, EGPUSwapchainComposition composition);

/**
 * @brief Changes the swapchain parameters for the given claimed window.
 * This function will fail if the requested present mode or swapchain composition are unsupported by the device. Check if the parameters are supported via
 * renderapi_does_window_support_present_mode / renderapi_does_window_support_gpu_composition prior to calling this function. PRESENTMODE_VSYNC with SWAPCHAINCOMPOSITION_SDR are
 * always supported.
 * @param device a GPU context.
 * @param window an SDL_Window that has been claimed.
 * @param swapchain_composition the desired composition of the swapchain.
 * @param present_mode the desired present mode for the swapchain.
 * @returns true if successful, false on error.
 */
RENDERAPI bool renderapi_set_gpu_swapchain_parameters(RenderDevice *device, RenderWindow *window, EGPUSwapchainComposition composition, EGPUPresentMode present_mode);

/**
 * @brief Creates a sampler object to be used when binding textures in a graphics workflow. Always the same parameters but good defaults.
 * @param device a GPU context.
 */
RENDERAPI Sampler *renderapi_create_sampler(RenderDevice *device);

/**
 * @brief Destroys sampler.
 * @param device a GPU context.
 * @param sampler a sampler to destroy.
 */
RENDERAPI void renderapi_release_sampler(RenderDevice *device, Sampler *sampler);

/**
 * @brief A convenvience function that uploads a texture, creates a sampler, creates a transform transfer and a GPU readonly buffers.
 * @param device a GPU context.
 * @param img CPU-side image.
 * @param format end format of the GPU Texture.
 * @param transform_data_buffer_size the size of the transform buffer
 * @param out_upload_data output layer data.
 * @returns true if successful, false on error.
 */
RENDERAPI bool renderapi_prepare_gpu_layer_data(RenderDevice *device, Image *img, EGPUTextureFormat format, size_t transform_data_buffer_size, GPULayerData *out_upload_data);

RENDERAPI bool renderapi_prepare_transform(RenderDevice* device, size_t transform_data_buffer_size, GPULayerData* out_upload_data);

/**
 * @brief Blocks the thread until the GPU is completely idle.
 * @param device a GPU context.
 */
RENDERAPI void renderapi_await_idle(RenderDevice *device);

#ifdef __cplusplus
}
#endif
