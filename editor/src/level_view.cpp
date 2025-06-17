#include "level_view.h"
#include "logger.h"
#include "renderapi.h"
#include "resources.h"
#include <QResizeEvent>
#include <QTimer>
#include <SDL3/SDL.h>
#include <SDL3/SDL_video.h>

#ifdef Q_OS_WIN
#include <windows.h>
#endif
#ifdef Q_OS_UNIX
#include <X11/Xlib.h>
#endif
#ifdef Q_OS_LINUX
#include <unistd.h>
#endif

SQLevelView::SQLevelView(QWidget *parent) : QWidget(parent), m_LastSize(size()) {
	setAttribute(Qt::WA_NativeWindow);
	setAttribute(Qt::WA_PaintOnScreen);
	setAttribute(Qt::WA_OpaquePaintEvent);
	setAttribute(Qt::WA_NoSystemBackground);
	QTimer *timer = new QTimer(this);
	connect(timer, &QTimer::timeout, [this]() { update(); });
	timer->start(16); // ~60 FPS
	QTimer *resize_monitor = new QTimer(this);
	connect(resize_monitor, &QTimer::timeout, [this]() {
		if (!isVisible())
			return;
		QSize current = QWidget::nativeParentWidget() ? QWidget::nativeParentWidget()->size() : size();
		if (current.isValid() && current != m_LastSize) {
			QResizeEvent fake_resize{current, m_LastSize};
			m_LastSize = current;
			resizeEvent(&fake_resize);
		}
	});
	resize_monitor->start(10); // ~20fps
}

SQLevelView::~SQLevelView() {
	SDL_ReleaseWindowFromGPUDevice(m_RenderDevice, m_SdlWindow);
	SDL_DestroyWindow(m_SdlWindow);
	renderapi_destroy_graphics_pipeline(m_RenderDevice, m_GfxPipeline);
	SDL_DestroyGPUDevice(m_RenderDevice);
}

void SQLevelView::showEvent(QShowEvent *event) {
	if (!m_Initialized) {
		m_Initialized = true;
		init_renderer();
	}
}

void SQLevelView::resizeEvent(QResizeEvent *event) {
	if (!event || !event->size().isValid())
		return;

	const QSize &size = event->size();
	SFTRACE("Setting size to %dx%d", size.width(), size.height());
	SDL_SetWindowSize(m_SdlWindow, size.width(), size.height());
	/* m_Viewport = renderapi_create_viewport(window()->x(), window()->y(), window()->width(), window()->height(), 0.1f, 1.0f); */
	/* SDL_SetWindowPosition(m_SdlWindow, window()->x(), window()->y()); */
	SDL_SyncWindow(m_SdlWindow);
}

void SQLevelView::paintEvent(QPaintEvent *event) {
	if (!m_Initialized)
		return;
	render_frame();
}

QPaintEngine *SQLevelView::paintEngine() const { return nullptr; }

void SQLevelView::init_renderer() {
	SDL_Init(SDL_INIT_VIDEO);
	void *native = reinterpret_cast<void *>(winId());
	SDL_PropertiesID props = SDL_CreateProperties();
	SDL_SetNumberProperty(props, SDL_PROP_WINDOW_CREATE_WIDTH_NUMBER, width());
	SDL_SetNumberProperty(props, SDL_PROP_WINDOW_CREATE_HEIGHT_NUMBER, height());
	SDL_SetBooleanProperty(props, SDL_PROP_WINDOW_CREATE_RESIZABLE_BOOLEAN, true);
	SDL_SetBooleanProperty(props, SDL_PROP_WINDOW_CREATE_FOCUSABLE_BOOLEAN, true);
	SDL_SetStringProperty(props, SDL_PROP_WINDOW_CREATE_TITLE_STRING, "Level View");

#ifdef Q_OS_WIN
	SDL_SetPointerProperty(props, SDL_PROP_WINDOW_CREATE_WIN32_HWND_POINTER, reinterpret_cast<void *>(winId()));
#elif defined(Q_OS_UNIX)
#if QT_CONFIG(xcb)
	SDL_SetNumberProperty(props, SDL_PROP_WINDOW_CREATE_X11_WINDOW_NUMBER, static_cast<Uint64>(winId()));
#elif defined(__linux__)
	// Wayland: external parenting not supported; use fallback logic or avoid parenting
	SDL_SetBooleanProperty(props, SDL_PROP_WINDOW_CREATE_HIDDEN_BOOLEAN, SDL_FALSE);
#endif
#endif
	m_SdlWindow = SDL_CreateWindowWithProperties(props);
	SDL_DestroyProperties(props);
	if (!m_SdlWindow) {
		SFFATAL("SDL_CreateWindowFrom failed: %s", SDL_GetError());
		return;
	}

	m_RenderDevice = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV | SDL_GPU_SHADERFORMAT_DXIL | SDL_GPU_SHADERFORMAT_MSL, true, NULL);
	if (!m_RenderDevice) {
		SFFATAL("GPUCreateDevice failed");
		return;
	}
	if (!SDL_ClaimWindowForGPUDevice(m_RenderDevice, m_SdlWindow)) {
		SFFATAL("GPUClaimWindow failed");
		return;
	}

	EGPUPresentMode present_mode = PRESENTMODE_VSYNC;
	if (renderapi_does_window_support_present_mode(m_RenderDevice, m_SdlWindow, PRESENTMODE_IMMEDIATE)) {
		present_mode = PRESENTMODE_IMMEDIATE;
	} else if (renderapi_does_window_support_present_mode(m_RenderDevice, m_SdlWindow, PRESENTMODE_MAILBOX)) {
		present_mode = PRESENTMODE_MAILBOX;
	}
	renderapi_set_gpu_swapchain_parameters(m_RenderDevice, m_SdlWindow, SWAPCHAINCOMPOSITION_SDR, present_mode);
	Shader *vertex_shader = renderapi_load_shader(m_RenderDevice, "assets/shaders/SPIRV/raw_triangle.vert.spv", SHADERSTAGE_VERTEX, SHADERFORMAT_SPIRV, 0, 0, 0, 0);
	if (!vertex_shader) {
		SFFATAL("Failed to load vertex shader");
		return;
	}
	Shader *pixel_shader = renderapi_load_shader(m_RenderDevice, "assets/shaders/SPIRV/solid_color.frag.spv", SHADERSTAGE_FRAGMENT, SHADERFORMAT_SPIRV, 0, 0, 0, 0);
	if (!pixel_shader) {
		SFFATAL("Failed to load pixel shader");
		return;
	}
	m_GfxPipeline = renderapi_create_graphics_pipeline_helpers(m_RenderDevice, m_SdlWindow, vertex_shader, pixel_shader, RASTERIZER_FILL_MODE_FILL);
	renderapi_release_shader(m_RenderDevice, vertex_shader);
	renderapi_release_shader(m_RenderDevice, pixel_shader);
	m_Viewport = renderapi_create_viewport(window()->x(), window()->y(), window()->width(), window()->height(), 0.1f, 1.0f);
}

void SQLevelView::render_frame() {
	GPUCommandBuffer *cmdbuf = renderapi_begin_cmdbuf(m_RenderDevice);
	if (!cmdbuf) {
		SFERROR("AcquireGPUCommandBuffer failed");
		return;
	}
	Texture *swapchain_texture;
	if (!renderapi_acquire_texture_wait(cmdbuf, m_SdlWindow, &swapchain_texture, NULL, NULL)) {
		renderapi_submit_cmdbuf(cmdbuf);
		SFERROR("WaitAndAcquireGPUSwapchainTexture failed");
		return;
	}
	if (swapchain_texture != NULL) {
		ColorTargetInfo color_target_info = renderapi_get_color_target_info(swapchain_texture, (Color){0.3f, 0.4f, 0.4f, 1.0f});
		RenderPass *render_pass = renderapi_begin_render_pass(cmdbuf, &color_target_info, 1, NULL);
		renderapi_bind_graphics_pipeline(render_pass, m_GfxPipeline);
		/* renderapi_set_viewport(render_pass, &m_Viewport); */
		renderapi_draw_gpu_primitives(render_pass, 3, 1, 0, 0);
		renderapi_end_render_pass(render_pass);
	}
	renderapi_submit_cmdbuf(cmdbuf);
}
