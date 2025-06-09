#include "app.h"
#include "SDL3/SDL_events.h"
#include "SDL3/SDL_video.h"
#include "platform.h"
#include <renderapi.h>
#include <resources.h>
#include <SDL3/SDL.h>

namespace app {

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

static AppResult::TYPE fail(const char *msg) {
	SDL_LogError(SDL_LOG_CATEGORY_CUSTOM, "Error: %s: %s", msg, SDL_GetError());
	return (AppResult::TYPE)SDL_APP_FAILURE;
}

AppResult::TYPE init(Context *ctx, InitParams params) {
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
	bool shader_comp_res = renderlib::res::compile_shader("assets/shaders/raw_triangle.vert.hlsl", EShaderStage::SDL_GPU_SHADERSTAGE_VERTEX, "assets/shaders/raw_triangle.vert");
	if(!shader_comp_res) {
		return fail("Failed to compile vertex shader");
	}
	ctx->vertex_shader = renderlib::res::load_shader(ctx->device, "assets/shaders/raw_triangle.vert", EShaderStage::SDL_GPU_SHADERSTAGE_VERTEX, renderlib::res::ShaderFormat::SPIRV, 0, 0, 0, 0);
	if(!ctx->vertex_shader) {
		return fail("Failed to load vertex shader");
	}
	shader_comp_res = renderlib::res::compile_shader("assets/shaders/solid_color.frag.hlsl", EShaderStage::SDL_GPU_SHADERSTAGE_FRAGMENT, "assets/shaders/solid_color.frag");
	if(!shader_comp_res) {
		return fail("Failed to compile pixel shader");
	}
	ctx->pixel_shader = renderlib::res::load_shader(ctx->device, "assets/shaders/solid_color.frag.hlsl", EShaderStage::SDL_GPU_SHADERSTAGE_FRAGMENT, renderlib::res::ShaderFormat::SPIRV, 0, 0, 0, 0);
	if(!ctx->pixel_shader) {
		return fail("Failed to load pixel shader");
	}
	return AppResult::Success;
}

int exec(Context *ctx) {
	int should_quit = 0;
	while (!should_quit) {
		SDL_Event evt;
		while (SDL_PollEvent(&evt)) {
			if (evt.type == SDL_EVENT_QUIT) {
				quit(ctx);
				should_quit = 1;
			}
		}
		if (should_quit)
			break;
		if (app::draw(ctx) != app::AppResult::Continue)
			return -1;
	}
	return 0;
}

AppResult::TYPE draw(Context *ctx) {
	GPUCommandBuffer *cmdbuf = renderlib::api::begin_cmdbuf(ctx->device);
	if (!cmdbuf) {
		return fail("AcquireGPUCommandBuffer failed");
	}
	Texture *swapchain_texture;
	if (!renderlib::api::acquire_texture_wait(cmdbuf, ctx->window, &swapchain_texture, NULL, NULL)) {
		return fail("WaitAndAcquireGPUSwapchainTexture failed");
	}
	if (swapchain_texture != NULL) {
		SDL_GPUColorTargetInfo color_target_info = {0};
		color_target_info.texture = swapchain_texture;
		color_target_info.clear_color = (SDL_FColor){0.3f, 0.4f, 0.5f, 1.0f};
		color_target_info.load_op = SDL_GPU_LOADOP_CLEAR;
		color_target_info.store_op = SDL_GPU_STOREOP_STORE;
		SDL_GPURenderPass *render_pass = SDL_BeginGPURenderPass(cmdbuf, &color_target_info, 1, NULL);
		SDL_EndGPURenderPass(render_pass);
	}
	renderlib::api::end_cmdbuf(cmdbuf);
	return AppResult::Continue;
}

void quit(Context *ctx) {
	if (!ctx)
		return;
	SDL_ReleaseWindowFromGPUDevice(ctx->device, ctx->window);
	SDL_DestroyWindow(ctx->window);
	SDL_DestroyGPUDevice(ctx->device);
}
} // namespace app
