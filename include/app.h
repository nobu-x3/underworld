#pragma once
#include "SDL3/SDL_gpu.h"
#include "core.h"

constexpr u32 window_start_width = 640;
constexpr u32 window_start_height = 480;

struct SDL_Window;
struct SDL_GPUDevice;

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
	SDL_GPUShader* vertex_shader;
	SDL_GPUShader* pixel_shader;
	SDL_GPURenderPass* render_pass;
} Context;

AppResult::TYPE init(Context *out_app, InitParams params);

void quit(Context *ctx);

int exec(Context* ctx);

AppResult::TYPE draw(Context* ctx);
} // namespace app
