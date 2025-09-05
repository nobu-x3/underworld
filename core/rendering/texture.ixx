module;
#include "SDL3/SDL_gpu.h"
struct SDL_Surface;

export module core:texture;

export import :types;
export import :vector;
export import :result;

export namespace core::render {

class Texture final {
  public:
	static stl::result<Texture> load(SDL_GPUDevice *device, const SDL_Surface *img, SDL_GPUCommandBuffer *cmdbuf, SDL_GPUTextureFormat format);
	Texture(const Texture &) = delete;
	Texture &operator=(const Texture &) = delete;
	Texture(Texture &&other) noexcept;
	Texture &operator=(Texture &&other) noexcept;
	~Texture();
	inline const SDL_GPUTexture *texture() const { return m_Texture; }
	inline SDL_GPUTexture *texture() { return m_Texture; }
	inline SDL_GPUSampler *sampler() { return m_Sampler; }
	inline const SDL_GPUSampler *sampler() const { return m_Sampler; }

  private:
	Texture(SDL_GPUTexture *texture, SDL_GPUSampler *sampler, SDL_GPUDevice *device);

  private:
	SDL_GPUTexture *m_Texture{nullptr};
	SDL_GPUSampler *m_Sampler{nullptr};
	SDL_GPUDevice *m_Device{nullptr}; // non-owning
};

class Atlas final {
  public:
	[[nodiscard]] static stl::result<SDL_Surface *> load_img(const char *path, u32 channels);
	[[nodiscard]] static stl::result<SDL_Surface *> load_img(char *buffer, u32 size, u32 channels);
	[[nodiscard]] static stl::result<Atlas> load(const char *path);

	Atlas(SDL_Surface *handle, stl::tvector<IRect> &&subtextures);
	Atlas(Atlas &&other) noexcept;
	Atlas &operator=(Atlas &&other) noexcept;
	Atlas(const Atlas &) = delete;
	Atlas &operator=(const Atlas &) = delete;
	~Atlas();

	inline SDL_Surface *handle() { return m_Handle; }
	inline const SDL_Surface *handle() const { return m_Handle; }
	inline stl::tvector<IRect> &subtextures() { return m_Subtextures; }
	inline const stl::tvector<IRect> &subtextures() const { return m_Subtextures; }

  private:
	SDL_Surface *m_Handle;
	stl::tvector<IRect> m_Subtextures;
};

} // namespace core::render