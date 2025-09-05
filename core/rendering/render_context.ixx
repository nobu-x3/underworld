module;
#include <string_view>
struct SDL_GPUDevice;
struct SDL_Window;
struct SDL_GPUGraphicsPipeline;
struct SDL_GPUCommandBuffer;

export module core:render_context;

export import :window;
export import :types;
export import :result;
export import :shader;
export import :texture;
export import :gpu_buffers;
export import :scene;

namespace core::gameplay {
class Scene;
}

export namespace core::render {

struct Viewport {
	f32 x;		   /**< The left offset of the viewport. */
	f32 y;		   /**< The top offset of the viewport. */
	f32 w;		   /**< The width of the viewport. */
	f32 h;		   /**< The height of the viewport. */
	f32 min_depth; /**< The minimum depth of the viewport. */
	f32 max_depth; /**< The maximum depth of the viewport. */
};

struct TilemapGPUData {
	Texture texture;
	TransferBuffer transform_transfer_data_buffer;
	GPUBuffer transform_ro_buffer;
	u32 texture_count;
};

class SceneRenderData {
  public:
	static stl::result<SceneRenderData> load(SDL_GPUDevice *device, SDL_Window *window, std::string_view vtx_shader_path, std::string_view frag_shader_path,
											 const gameplay::Scene &gameplay_scene);
	SceneRenderData(const SceneRenderData &) = delete;
	SceneRenderData &operator=(const SceneRenderData &) = delete;
	SceneRenderData(SceneRenderData &&other) noexcept;
	SceneRenderData &operator=(SceneRenderData &&other) noexcept;
	~SceneRenderData();
	stl::result<> upload_tilemap_transforms(SDL_GPUCommandBuffer *cmdbuf, const gameplay::Scene &scene);
	inline SDL_GPUGraphicsPipeline *gfx_pipeline() const { return m_GfxPipeline; }
	inline const stl::tvector<TilemapGPUData> &tilemaps() const { return m_Tilemaps; }
	inline stl::tvector<TilemapGPUData> &tilemaps() { return m_Tilemaps; }
	inline const stl::tvector<gameplay::LayerIndex> &indices() const { return m_Indices; }
	inline stl::tvector<gameplay::LayerIndex> &indices() { return m_Indices; }

  private:
	SceneRenderData(SDL_GPUDevice *device, SDL_GPUGraphicsPipeline *gfx_pipeline, stl::tvector<TilemapGPUData> &&tilemaps, stl::tvector<gameplay::LayerIndex> &&indices);

  private:
	SDL_GPUDevice *m_Device; // non-owning
	SDL_GPUGraphicsPipeline *m_GfxPipeline;
	stl::tvector<TilemapGPUData> m_Tilemaps = stl::make_vector<TilemapGPUData>(mem::MemTag::Render);
	stl::tvector<gameplay::LayerIndex> m_Indices = stl::make_vector<gameplay::LayerIndex>(mem::MemTag::Render);
};

class RenderContext {
  public:
	RenderContext(Window *window);
	~RenderContext();
	inline SDL_GPUDevice *device() { return m_Device; }
	inline const SDL_GPUDevice *device() const { return m_Device; }
	stl::result<> rebuild_viewport();
	stl::result<> draw(SceneRenderData &render_data);

  private:
	SDL_Window *m_Window;
	SDL_GPUDevice *m_Device;
	Viewport m_Viewport;
};
} // namespace core::render
