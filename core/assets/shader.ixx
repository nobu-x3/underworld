module;
#include <string_view>

struct SDL_GPUDevice;
struct SDL_GPUShader;

export module core:shader;
export import :types;
export import :result;

export namespace core::render {

struct ShaderInputConfig {
	std::string_view shader_fullpath{""};
	u32 stage{0};
	u32 format{0};
	u32 sampler_count{0};
	u32 uniform_buffer_count{0};
	u32 storage_buffer_count{0};
	u32 storage_texture_count{0};
};

class Shader {
  public:
	Shader(Shader &&other) noexcept;
	Shader &operator=(Shader &&other) noexcept;
	~Shader();
	static stl::result<Shader> load(SDL_GPUDevice *device, const ShaderInputConfig &config);
	inline SDL_GPUShader *handle() { return m_Handle; }
	inline const SDL_GPUShader *handle() const { return m_Handle; }

  private:
	Shader();
	Shader(SDL_GPUDevice *device, SDL_GPUShader *handle);

  private:
	SDL_GPUShader *m_Handle{nullptr};
	SDL_GPUDevice *m_Device{nullptr}; // non-owning
};
} // namespace core::render
