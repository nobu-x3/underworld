module;
struct SDL_GPUDevice;
struct SDL_Window;

export module core:render_context;

import :window;

export namespace render {
class RenderContext {
  public:
	RenderContext(Window *window);
	~RenderContext();

  private:
	SDL_Window *m_Window;
	SDL_GPUDevice *m_Device;
};
} // namespace render