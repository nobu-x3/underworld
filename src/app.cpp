#include "app.h"
#include "SDL3/SDL_events.h"
#include "SDL3/SDL_video.h"
#include <SDL3/SDL.h>
#include <renderapi.h>
#include <resources.h>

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
	Shader *vertex_shader = renderlib::res::load_shader(ctx->device, "assets/shaders/SPIRV/raw_triangle.vert.spv", EShaderStage::SDL_GPU_SHADERSTAGE_VERTEX,
														renderlib::res::ShaderFormat::SPIRV, 0, 0, 0, 0);
	if (!vertex_shader) {
		return fail("Failed to load vertex shader");
	}
	defer { renderlib::res::release_shader(ctx->device, vertex_shader); };
	Shader *pixel_shader = renderlib::res::load_shader(ctx->device, "assets/shaders/SPIRV/solid_color.frag.spv", EShaderStage::SDL_GPU_SHADERSTAGE_FRAGMENT,
													   renderlib::res::ShaderFormat::SPIRV, 0, 0, 0, 0);
	if (!pixel_shader) {
		return fail("Failed to load pixel shader");
	}
	defer { renderlib::res::release_shader(ctx->device, pixel_shader); };
	ctx->gfx_pipeline = renderlib::api::create_graphics_pipeline(ctx->device, ctx->window, vertex_shader, pixel_shader, renderlib::api::RasterizerFillMode::FILL);
    ctx->viewport = renderlib::api::create_viewport(0, 0, 640, 480, 0.1f, 1.0f);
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
	defer { renderlib::api::submit_cmdbuf(cmdbuf); };
	if (!cmdbuf) {
		return fail("AcquireGPUCommandBuffer failed");
	}
	Texture *swapchain_texture;
	if (!renderlib::api::acquire_texture_wait(cmdbuf, ctx->window, &swapchain_texture, NULL, NULL)) {
		return fail("WaitAndAcquireGPUSwapchainTexture failed");
	}
	if (swapchain_texture != NULL) {
		ColorTargetInfo color_target_info = renderlib::api::get_color_target_info(swapchain_texture, (Color){0.3f, 0.4f, 0.4f, 1.0f});
		RenderPass *render_pass = renderlib::api::begin_render_pass(cmdbuf, &color_target_info, 1, NULL);
		defer { renderlib::api::end_render_pass(render_pass); };
        renderlib::api::bind_graphics_pipeline(render_pass, ctx->gfx_pipeline);
        renderlib::api::set_viewport(render_pass, &ctx->viewport);
        renderlib::api::draw_gpu_primitives(render_pass, 3, 1, 0, 0);
	}
	return AppResult::Continue;
}

void quit(Context *ctx) {
	if (!ctx)
		return;
	SDL_ReleaseWindowFromGPUDevice(ctx->device, ctx->window);
	SDL_DestroyWindow(ctx->window);
    renderlib::api::destroy_graphics_pipeline(ctx->device, ctx->gfx_pipeline);
	SDL_DestroyGPUDevice(ctx->device);
}
} // namespace app
