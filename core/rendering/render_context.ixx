module;
struct SDL_GPUDevice;
struct SDL_Window;

export module core:render_context;

export import :window;
export import :types;
export import :result;

export namespace core::render {

struct Viewport {
	f32 x;		   /**< The left offset of the viewport. */
	f32 y;		   /**< The top offset of the viewport. */
	f32 w;		   /**< The width of the viewport. */
	f32 h;		   /**< The height of the viewport. */
	f32 min_depth; /**< The minimum depth of the viewport. */
	f32 max_depth; /**< The maximum depth of the viewport. */
};

class RenderContext {
  public:
	RenderContext(Window *window);
	~RenderContext();
	inline SDL_GPUDevice *device() { return m_Device; }
	inline const SDL_GPUDevice *device() const { return m_Device; }
	stl::result<> rebuild_viewport();
	stl::result<> draw();

  private:
	SDL_Window *m_Window;
	SDL_GPUDevice *m_Device;
	Viewport m_Viewport;
};
} // namespace core::render
