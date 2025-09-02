module;
struct SDL_Surface;

export module core:texture;

export import :types;
export import :vector;
export import :result;

export namespace core::render {

class Atlas final {
  public:
	[[nodiscard]] static stl::result<SDL_Surface *> load_texture(const char *path, u32 channels);
	[[nodiscard]] static stl::result<SDL_Surface *> load_texture(char *buffer, u32 size, u32 channels);

	Atlas(SDL_Surface *handle, stl::tvector<IRect> &&subtextures);
	Atlas(Atlas &&other) noexcept;
	Atlas &operator=(Atlas &&other) noexcept;
	Atlas(const Atlas &) = delete;
	Atlas &operator=(const Atlas &) = delete;
	~Atlas();

	inline SDL_Surface *handle() { return m_Handle; }
	inline SDL_Surface *handle() const { return m_Handle; }

  private:
	SDL_Surface *m_Handle;
	stl::tvector<IRect> m_Subtextures;
};

} // namespace core::render