#pragma once
#include "core.h"
#include "render_platform.h"
#include <scene/scene_data.h>

#define WINDOW_START_WIDTH 640
#define WINDOW_START_HEIGHT 480

typedef enum AppResult { APPRESULT_CONTINUE, APPRESULT_SUCCESS, APPRESULT_FAILURE, APPRESULT_QUIT } AppResult;

typedef struct AppInitParams {
	const char *window_name;
	u64 window_flags;
} AppInitParams;
typedef struct AppContext {
	RenderWindow *window;
	Scene* current_scene;
	GraphicsPipeline *gfx_pipeline;
	Viewport viewport;
	RenderDevice *device;
	darray_gpu_layer_data current_scene_tilemap_layers_gpu_data;
	darray_gpu_layer_data current_scene_logic_layers_gpu_data;
} AppContext;

AppResult app_init(AppContext *out_app, AppInitParams params);

void app_quit(AppContext *ctx);

int app_exec(AppContext *ctx);

AppResult app_draw(AppContext *ctx);
