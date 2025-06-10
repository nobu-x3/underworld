#pragma once
#include "core.h"
#include "render_platform.h"

constexpr u32 window_start_width = 640;
constexpr u32 window_start_height = 480;

struct SDL_Window;

namespace app {

namespace AppResult {
typedef enum TYPE {
	Continue,
	Success,
	Failure,
    Quit
} TYPE;
}

typedef struct InitParams {
	const char *window_name;
	u64 window_flags;
} InitParams;
typedef struct Context {
	SDL_Window *window;
	SDL_GPUDevice *device;
    GraphicsPipeline* gfx_pipeline;
    Viewport viewport;
} Context;

AppResult::TYPE init(Context *out_app, InitParams params);

void quit(Context *ctx);

int exec(Context* ctx);

AppResult::TYPE draw(Context* ctx);
} // namespace app
