#pragma once
#include "core.h"
#include "render_platform.h"

#define WINDOW_START_WIDTH 640
#define WINDOW_START_HEIGHT 480

typedef enum AppResult { APPRESULT_CONTINUE, APPRESULT_SUCCESS, APPRESULT_FAILURE, APPRESULT_QUIT } AppResult;

typedef struct AppInitParams {
	const char *window_name;
	u64 window_flags;
} AppInitParams;
typedef struct AppContext {
	RenderWindow *window;
	RenderDevice *device;
	GraphicsPipeline *gfx_pipeline;
	Viewport viewport;
} AppContext;

AppResult app_init(AppContext *out_app, AppInitParams params);

void app_quit(AppContext *ctx);

int app_exec(AppContext *ctx);

AppResult app_draw(AppContext *ctx);
