module;
#include <string_view>

struct SDL_GPUDevice;
struct SDL_GPUShader;

export module core:shader;
export import :types;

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
	Shader(SDL_GPUDevice *device, const ShaderInputConfig &config);
	~Shader();
	inline SDL_GPUShader *handle() { return m_Handle; }
	inline const SDL_GPUShader *handle() const { return m_Handle; }

  private:
	SDL_GPUShader *m_Handle{nullptr};
	SDL_GPUDevice *m_Device{nullptr}; // non-owning
};
} // namespace core::render
