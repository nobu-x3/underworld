#include "app.h"
#include "SDL3/SDL_events.h"
#include "SDL3/SDL_video.h"
#include <SDL3/SDL.h>
#include <render_platform.h>
#include <renderapi.h>
#include <resources.h>
#include <scene/scene_data.h>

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

	Shader *vertex_shader = renderapi_load_shader(ctx->device, "assets/shaders/SPIRV/raw_triangle.vert.spv", SHADERSTAGE_VERTEX, SHADERFORMAT_SPIRV, 0, 0, 0, 0);
	if (!vertex_shader) {
		return fail("Failed to load vertex shader");
	}
	defer { renderapi_release_shader(ctx->device, vertex_shader); };
	Shader *pixel_shader = renderapi_load_shader(ctx->device, "assets/shaders/SPIRV/solid_color.frag.spv", SHADERSTAGE_FRAGMENT, SHADERFORMAT_SPIRV, 0, 0, 0, 0);
	if (!pixel_shader) {
		return fail("Failed to load pixel shader");
	}
	defer { renderapi_release_shader(ctx->device, pixel_shader); };
	ctx->gfx_pipeline = renderapi_create_graphics_pipeline_helpers(ctx->device, ctx->window, vertex_shader, pixel_shader, RASTERIZER_FILL_MODE_FILL);
	ctx->viewport = renderapi_create_viewport(0, 0, 640, 480, 0.1f, 1.0f);
	Scene scene;
	if (!scene_load("assets/scenes/test_scene.scene", &scene)) {
		return APPRESULT_FAILURE;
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
	if (swapchain_texture != NULL) {
		ColorTargetInfo color_target_info = renderapi_get_color_target_info(swapchain_texture, (Color){0.3f, 0.4f, 0.4f, 1.0f});
		RenderPass *render_pass = renderapi_begin_render_pass(cmdbuf, &color_target_info, 1, NULL);
		defer { renderapi_end_render_pass(render_pass); };
		renderapi_bind_graphics_pipeline(render_pass, ctx->gfx_pipeline);
		renderapi_set_viewport(render_pass, &ctx->viewport);
		renderapi_draw_gpu_primitives(render_pass, 3, 1, 0, 0);
	}
	return APPRESULT_CONTINUE;
}

void app_quit(AppContext *ctx) {
	if (!ctx)
		return;
	SDL_ReleaseWindowFromGPUDevice(ctx->device, ctx->window);
	SDL_DestroyWindow(ctx->window);
	renderapi_destroy_graphics_pipeline(ctx->device, ctx->gfx_pipeline);
	SDL_DestroyGPUDevice(ctx->device);
}
