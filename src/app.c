#include "app.h"
#include "SDL3/SDL_events.h"
#include "SDL3/SDL_video.h"
#include "entities/components/spritebook.h"
#include "entities/components/transform2d.h"
#include "entities/entity.h"
#include "memory/sfmemory.h"
#include "resources/atlas.h"
#include "scene/scene_data.h"
#include "types/mat3.h"
#include <SDL3/SDL.h>
#include <render_platform.h>
#include <renderapi.h>
#include <resources.h>
#include <types/mat4.h>
#include <types/sprites.h>

static bool app_lifecycle_watcher(void *userdata, SDL_Event *event) {
	/* This callback may be on a different thread, so let's
	 * push these events as USER events so they appear
	 * in the main thread's event loop.
	 *
	 * That allows us to cancel drawing before/after we finish
	 * drawing a frame, rather than mid-draw (which can crash!).
	 */
	if (event->type == SDL_EVENT_DID_ENTER_BACKGROUND) {
		SDL_Event evt;
		evt.type = SDL_EVENT_USER;
		evt.user.code = 0;
		SDL_PushEvent(&evt);
	} else if (event->type == SDL_EVENT_WILL_ENTER_FOREGROUND) {
		SDL_Event evt;
		evt.type = SDL_EVENT_USER;
		evt.user.code = 1;
		SDL_PushEvent(&evt);
	}
	return false;
}

static AppResult fail(const char *msg) {
	SDL_LogError(SDL_LOG_CATEGORY_CUSTOM, "Error: %s: %s", msg, SDL_GetError());
	return (AppResult)SDL_APP_FAILURE;
}

AppResult app_init(AppContext *ctx, AppInitParams params) {
	if (!SDL_Init(SDL_INIT_VIDEO)) {
		return fail("Failed to initialize SDL");
	}
	SDL_AddEventWatch(app_lifecycle_watcher, NULL);
	ctx->device = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV | SDL_GPU_SHADERFORMAT_DXIL | SDL_GPU_SHADERFORMAT_MSL, true, NULL);
	if (!ctx->device) {
		return fail("GPUCreateDevice failed");
	}
	ctx->window = SDL_CreateWindow(params.window_name, 640, 480, params.window_flags);
	if (!ctx->window) {
		return fail("CreateWindow failed");
	}
	if (!SDL_ClaimWindowForGPUDevice(ctx->device, ctx->window)) {
		return fail("GPUClaimWindow failed");
	}
	EGPUPresentMode present_mode = PRESENTMODE_VSYNC;
	if (renderapi_does_window_support_present_mode(ctx->device, ctx->window, PRESENTMODE_IMMEDIATE)) {
		present_mode = PRESENTMODE_IMMEDIATE;
	} else if (renderapi_does_window_support_present_mode(ctx->device, ctx->window, PRESENTMODE_MAILBOX)) {
		present_mode = PRESENTMODE_MAILBOX;
	}
	renderapi_set_gpu_swapchain_parameters(ctx->device, ctx->window, SWAPCHAINCOMPOSITION_SDR, present_mode);
	Shader *vertex_shader = renderapi_load_shader(ctx->device, "assets/shaders/SPIRV/pull_sprite_batch.vert.spv", SHADERSTAGE_VERTEX, SHADERFORMAT_SPIRV, 0, 1, 1, 0);
	if (!vertex_shader) {
		return fail("Failed to load vertex shader");
	}
	defer { renderapi_release_shader(ctx->device, vertex_shader); };
	Shader *pixel_shader = renderapi_load_shader(ctx->device, "assets/shaders/SPIRV/textured_quad.frag.spv", SHADERSTAGE_FRAGMENT, SHADERFORMAT_SPIRV, 1, 0, 0, 0);
	if (!pixel_shader) {
		return fail("Failed to load pixel shader");
	}
	defer { renderapi_release_shader(ctx->device, pixel_shader); };
	ctx->gfx_pipeline = renderapi_create_graphics_pipeline_helpers(ctx->device, ctx->window, vertex_shader, pixel_shader, RASTERIZER_FILL_MODE_FILL);
	ctx->viewport = renderapi_create_viewport(0, 0, 640, 480, 0.1f, 1.0f);
	ctx->current_scene = sfalloc(MEMORY_TAG_SCENE, sizeof(Scene));
	if (!scene_load("assets/scenes/test_scene.scene", ctx->current_scene)) {
		return APPRESULT_FAILURE;
	}
	if (ctx->current_scene->tilemaps.base.length) {
		ctx->current_scene_tilemap_layers_gpu_data = darray_gpu_layer_data_reserve(ctx->current_scene->tilemaps.base.length);
	}
	if (ctx->current_scene->logic_layers.base.length) {
		ctx->current_scene_logic_layers_gpu_data = darray_gpu_layer_data_reserve(ctx->current_scene->logic_layers.base.length);
	}
	for (int i = 0; i < ctx->current_scene->layers.base.length; ++i) {
		LayerIndex layer_index = ctx->current_scene->layers.data[i];
		switch (layer_index.layer_type) {
		case LAYERTYPE_LOGIC: {
			LogicLayer layer = ctx->current_scene->logic_layers.data[layer_index.index];
			for (int e = 0; e < layer.root_entities.base.length; ++e) {
				entity_t entity = layer.root_entities.data[e];
				// For now we're assuming unique atlases for spritebooks but obviously this will have to be improved
				// TODO: Make it efficient by reusing atlases
				if (entity_mgr_valid(&layer.mgr, entity) && spritebook_has(&layer.spritebook_pool, entity)) {
					spritebook_t *spritebook = spritebook_get(&layer.spritebook_pool, entity);
					atlas_t *atlas = hashmap_atlas_get(&ctx->current_scene->atlas_reg.map, &spritebook->atlas_hash);
					if (!renderapi_prepare_gpu_layer_data(ctx->device, atlas->img, TEXTUREFORMAT_R8G8B8A8_UNORM, sizeof(SpriteInstance),
														  &ctx->current_scene_logic_layers_gpu_data.data[layer_index.index])) {
						return APPRESULT_FAILURE;
					}
					++ctx->current_scene_logic_layers_gpu_data.base.length;
				}
			}
		} break;
		case LAYERTYPE_TILEMAP: {
			int sprite_count = ctx->current_scene->tilemaps.data[layer_index.index].texture_refs.base.length;
			atlas_t *atlas = hashmap_atlas_get(&ctx->current_scene->atlas_reg.map, &ctx->current_scene->tilemaps.data[i].atlas_hash);
			if (!renderapi_prepare_gpu_layer_data(ctx->device, atlas->img, TEXTUREFORMAT_R8G8B8A8_UNORM, sizeof(SpriteInstance) * sprite_count,
												  &ctx->current_scene_tilemap_layers_gpu_data.data[i])) {
				return APPRESULT_FAILURE;
			}
			++ctx->current_scene_tilemap_layers_gpu_data.base.length;
		} break;
		}
	}
	return APPRESULT_SUCCESS;
}

int app_exec(AppContext *ctx) {
	int should_quit = 0;
	while (!should_quit) {
		SDL_Event evt;
		while (SDL_PollEvent(&evt)) {
			if (evt.type == SDL_EVENT_QUIT) {
				app_quit(ctx);
				should_quit = 1;
			}
		}
		if (should_quit)
			break;
		if (app_draw(ctx) != APPRESULT_CONTINUE)
			return -1;
	}
	return 0;
}

static void upload_spritebook_data(LogicLayer *layer, entity_t entity, AppContext *ctx, GPULayerData gpu_data) {
	assert(layer);
	assert(ctx);
	if (!entity_mgr_valid(&layer->mgr, entity))
		return;
	transform2d_t *transform = transform2d_get(&layer->transform_pool, entity);
	if (spritebook_has(&layer->spritebook_pool, entity)) {
		spritebook_t *spritebook = spritebook_get(&layer->spritebook_pool, entity);
		atlas_t *atlas = hashmap_atlas_get(&ctx->current_scene->atlas_reg.map, &spritebook->atlas_hash);
		SpriteInstance *data_ptr = renderapi_map_gpu_transfer_buffer(ctx->device, gpu_data.transform_transfer_data_buffer, false);
		defer { renderapi_unmap_gpu_transfer_buffer(ctx->device, gpu_data.transform_transfer_data_buffer); };
		u32 current_subtexture_index = ((u64)(spritebook->accum / spritebook->rate)) % atlas->subtexture_rects.base.length;
		irect rect = atlas->subtexture_rects.data[current_subtexture_index];
		result_mat3 tr_res = transform2d_world(&layer->mgr, &layer->transform_pool, entity);
		mat3 scale_mat = mat3_scale((vec2){rect.width, rect.height});
		mat3 scaled_transform = mat3_mul(scale_mat, tr_res.value);
		data_ptr->tex_w = rect.width / (float)atlas->img->w;
		data_ptr->tex_h = rect.height / (float)atlas->img->h;
		data_ptr->tex_u = rect.x / (float)atlas->img->w;
		data_ptr->tex_v = rect.y / (float)atlas->img->h;
		data_ptr->transform = scaled_transform;
		data_ptr->r = 1.0f;
		data_ptr->g = 1.0f;
		data_ptr->b = 1.0f;
		data_ptr->a = 1.0f;
	}
	entity_t child = transform->first_child;
	upload_spritebook_data(layer, child, ctx, gpu_data);
	entity_t sibling = transform->next_sibling;
	upload_spritebook_data(layer, sibling, ctx, gpu_data);
}

static void upload_logic_layer(AppContext *ctx, GPUCommandBuffer *cmdbuf, mat4 camera_matrix, GPULayerData gpu_data, LayerIndex layer_index) {
	assert(ctx);
	assert(ctx->current_scene);
	assert(cmdbuf);
	assert(layer_index.layer_type == LAYERTYPE_LOGIC);
	assert(layer_index.index < ctx->current_scene->logic_layers.base.length);
	LogicLayer layer = ctx->current_scene->logic_layers.data[layer_index.index];
	for (int e = 0; e < layer.root_entities.base.length; ++e) {
		entity_t entity = layer.root_entities.data[e];
		upload_spritebook_data(&layer, entity, ctx, gpu_data);
	}
	GPUCopyPass *copy_pass = renderapi_begin_copy_pass(cmdbuf);
	defer { renderapi_end_copy_pass(copy_pass); };
	renderapi_upload_to_gpu_buffer(copy_pass,
								   &(GPUTransferBufferLocation){
									   .transfer_buffer = gpu_data.transform_transfer_data_buffer,
									   .offset = 0,
								   },
								   &(GPUBufferRegion){
									   .buffer = gpu_data.transform_ro_buffer,
									   .offset = 0,
									   .size = sizeof(SpriteInstance),
								   },
								   false);
}

static void upload_tilemap_layer(AppContext *ctx, GPUCommandBuffer *cmdbuf, mat4 camera_matrix, GPULayerData gpu_data, LayerIndex layer_index) {
	assert(ctx);
	assert(ctx->current_scene);
	assert(cmdbuf);
	assert(layer_index.layer_type == LAYERTYPE_TILEMAP);
	assert(layer_index.index < ctx->current_scene->tilemaps.base.length);
	TilemapLayer cpu_layer_data = ctx->current_scene->tilemaps.data[layer_index.index];
	int sprite_count = ctx->current_scene->tilemaps.data[layer_index.index].texture_refs.base.length;
	atlas_t *atlas = hashmap_atlas_get(&ctx->current_scene->atlas_reg.map, &cpu_layer_data.atlas_hash);
	SpriteInstance *data_ptr = renderapi_map_gpu_transfer_buffer(ctx->device, gpu_data.transform_transfer_data_buffer, false);
	defer { renderapi_unmap_gpu_transfer_buffer(ctx->device, gpu_data.transform_transfer_data_buffer); };
	for (int i = 0; i < cpu_layer_data.texture_refs.base.length; ++i) {
		texture_ref_t texture_ref = cpu_layer_data.texture_refs.data[i];
		irect rect = atlas->subtexture_rects.data[texture_ref.subtexture_index];
		mat3 transform = mat3_from_trs((vec2){texture_ref.position.x, texture_ref.position.y}, TO_RAD(0.f), (vec2){rect.width, rect.height});
		data_ptr[i].tex_w = rect.width / (float)atlas->img->w;
		data_ptr[i].tex_h = rect.height / (float)atlas->img->h;
		data_ptr[i].tex_u = rect.x / (float)atlas->img->w;
		data_ptr[i].tex_v = rect.y / (float)atlas->img->h;
		data_ptr[i].r = 1.0f;
		data_ptr[i].g = 1.0f;
		data_ptr[i].b = 1.0f;
		data_ptr[i].a = 1.0f;
	}
	GPUCopyPass *copy_pass = renderapi_begin_copy_pass(cmdbuf);
	defer { renderapi_end_copy_pass(copy_pass); };
	renderapi_upload_to_gpu_buffer(copy_pass,
								   &(GPUTransferBufferLocation){
									   .transfer_buffer = gpu_data.transform_transfer_data_buffer,
									   .offset = 0,
								   },
								   &(GPUBufferRegion){
									   .buffer = gpu_data.transform_ro_buffer,
									   .offset = 0,
									   .size = sizeof(SpriteInstance) * sprite_count,
								   },
								   false);
}

static void upload_gpu_data(AppContext *ctx, mat4 camera_matrix, GPUCommandBuffer *cmdbuf) {
	for (int i = 0; i < ctx->current_scene_tilemap_layers_gpu_data.base.length; ++i) {
		LayerIndex layer_index = ctx->current_scene->layers.data[i];
		switch (layer_index.layer_type) {
		case LAYERTYPE_LOGIC: {
			GPULayerData gpu_layer_data = ctx->current_scene_logic_layers_gpu_data.data[i];
			upload_logic_layer(ctx, cmdbuf, camera_matrix, gpu_layer_data, layer_index);
		} break;
		case LAYERTYPE_TILEMAP: {
			GPULayerData gpu_layer_data = ctx->current_scene_tilemap_layers_gpu_data.data[i];
			upload_tilemap_layer(ctx, cmdbuf, camera_matrix, gpu_layer_data, layer_index);
			break;
		}
		}
	}
}

AppResult app_draw(AppContext *ctx) {
	GPUCommandBuffer *cmdbuf = renderapi_begin_cmdbuf(ctx->device);
	defer { renderapi_submit_cmdbuf(cmdbuf); };
	if (!cmdbuf) {
		return fail("AcquireGPUCommandBuffer failed");
	}
	Texture *swapchain_texture;
	if (!renderapi_acquire_texture_wait(cmdbuf, ctx->window, &swapchain_texture, NULL, NULL)) {
		return fail("WaitAndAcquireGPUSwapchainTexture failed");
	}
	mat4 camera_matrix = mat4_create_ortho_off_center(0, 640, 480, 0, 0, -1);
	for (int i = 0; i < ctx->current_scene->logic_layers.base.length; ++i) {
		scene_logic_update(ctx->current_scene, 0.16f, i);
	}
	upload_gpu_data(ctx, camera_matrix, cmdbuf);
	if (swapchain_texture != NULL) {
		ColorTargetInfo color_target_info = renderapi_get_color_target_info(swapchain_texture, (Color){0.3f, 0.4f, 0.4f, 1.0f});
		RenderPass *render_pass = renderapi_begin_render_pass(cmdbuf, &color_target_info, 1, NULL);
		defer { renderapi_end_render_pass(render_pass); };
		renderapi_set_viewport(render_pass, &ctx->viewport);
		renderapi_bind_graphics_pipeline(render_pass, ctx->gfx_pipeline);
		for (int i = 0; i < ctx->current_scene->layers.base.length; ++i) {
			LayerIndex layer_index = ctx->current_scene->layers.data[i];
			GPULayerData gpu_data = layer_index.layer_type == LAYERTYPE_TILEMAP ? ctx->current_scene_tilemap_layers_gpu_data.data[layer_index.index]
																				: ctx->current_scene_logic_layers_gpu_data.data[layer_index.index];
			renderapi_bind_vertex_storage_buffer(render_pass, 0, &gpu_data.transform_ro_buffer, 1);
			renderapi_bind_fragment_samplers(render_pass, 0,
											 &(GPUTextureSamplerBinding){
												 .sampler = gpu_data.sampler,
												 .texture = gpu_data.texture,
											 },
											 1);
			renderapi_push_vertex_uniform_data(cmdbuf, 0, &camera_matrix, sizeof(mat4));
			int sprite_count = layer_index.layer_type == LAYERTYPE_TILEMAP ? ctx->current_scene->tilemaps.data[i].texture_refs.base.length : 1;
			renderapi_draw_gpu_primitives(render_pass, 6 * sprite_count, 1, 0, 0);
		}
	}
	return APPRESULT_CONTINUE;
}

void app_quit(AppContext *ctx) {
	if (!ctx)
		return;
	SDL_ReleaseWindowFromGPUDevice(ctx->device, ctx->window);
	SDL_DestroyWindow(ctx->window);
	renderapi_destroy_graphics_pipeline(ctx->device, ctx->gfx_pipeline);
	for (int i = 0; i < ctx->current_scene_tilemap_layers_gpu_data.base.length; ++i) {
		renderapi_release_gpu_transfer_buffer(ctx->device, ctx->current_scene_tilemap_layers_gpu_data.data[i].transform_transfer_data_buffer);
		renderapi_release_gpu_buffer(ctx->device, ctx->current_scene_tilemap_layers_gpu_data.data[i].transform_ro_buffer);
		renderapi_release_sampler(ctx->device, ctx->current_scene_tilemap_layers_gpu_data.data[i].sampler);
		renderapi_release_gpu_texture(ctx->device, ctx->current_scene_tilemap_layers_gpu_data.data[i].texture);
	}
	renderapi_await_idle(ctx->device);
	darray_gpu_layer_data_destroy(&ctx->current_scene_tilemap_layers_gpu_data);
	sffree(ctx->current_scene, MEMORY_TAG_SCENE, sizeof(Scene));
	SDL_DestroyGPUDevice(ctx->device);
}
