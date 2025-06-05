#include "app.h"
#include "SDL3/SDL_events.h"
#include "SDL3/SDL_gpu.h"
#include "SDL3/SDL_video.h"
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
	ctx->Device = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV | SDL_GPU_SHADERFORMAT_DXIL | SDL_GPU_SHADERFORMAT_MSL, true, NULL);
	if (!ctx->Device) {
		return fail("GPUCreateDevice failed");
	}
	ctx->Window = SDL_CreateWindow(params.window_name, 640, 480, params.window_flags);
	if (!ctx->Window) {
		return fail("CreateWindow failed");
	}
	if (!SDL_ClaimWindowForGPUDevice(ctx->Device, ctx->Window)) {
		return fail("GPUClaimWindow failed");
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
	SDL_GPUCommandBuffer *cmdbuf = SDL_AcquireGPUCommandBuffer(ctx->Device);
	if (!cmdbuf) {
		return fail("AcquireGPUCommandBuffer failed");
	}
	SDL_GPUTexture *swapchainTexture;
	if (!SDL_WaitAndAcquireGPUSwapchainTexture(cmdbuf, ctx->Window, &swapchainTexture, NULL, NULL)) {
		return fail("WaitAndAcquireGPUSwapchainTexture failed");
	}
	if (swapchainTexture != NULL) {
		SDL_GPUColorTargetInfo colorTargetInfo = {0};
		colorTargetInfo.texture = swapchainTexture;
		colorTargetInfo.clear_color = (SDL_FColor){0.3f, 0.4f, 0.5f, 1.0f};
		colorTargetInfo.load_op = SDL_GPU_LOADOP_CLEAR;
		colorTargetInfo.store_op = SDL_GPU_STOREOP_STORE;
		SDL_GPURenderPass *renderPass = SDL_BeginGPURenderPass(cmdbuf, &colorTargetInfo, 1, NULL);
		SDL_EndGPURenderPass(renderPass);
	}
	SDL_SubmitGPUCommandBuffer(cmdbuf);
	return AppResult::Continue;
}

void quit(Context *ctx) {
	if (!ctx)
		return;
	SDL_ReleaseWindowFromGPUDevice(ctx->Device, ctx->Window);
	SDL_DestroyWindow(ctx->Window);
	SDL_DestroyGPUDevice(ctx->Device);
}
} // namespace app
