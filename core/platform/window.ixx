module;
struct SDL_Window;

export module core:window;
export import :types;

export namespace core {
struct WindowConfig {
	const char *title = "Sapfire";
	i32 width = 800, height = 600;
};

class Window {
  public:
	Window(WindowConfig config);
	~Window();
	Window(const Window &) = delete;
	Window &operator=(const Window &) = delete;
	Window(Window &&other) noexcept;
	Window &operator=(Window &&other) noexcept;

	inline SDL_Window *handle() { return m_Window; }

  private:
	SDL_Window *m_Window;
};
} // namespace core
