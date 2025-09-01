module;

export module core:scene;

export import :types;
export import :vector;
export import :memory;
export import :string;
export import :result;

export namespace core::gameplay {
enum class ELayerType { Tilemap, Logic };

struct LayerIndex {
	u32 index;
	ELayerType type;
	LayerIndex(u32 ind, ELayerType t) : index(ind), type(t) {}
};

struct Tilemap {
	u64 atlas_hash = 0;
	stl::tvector<TextureRef> texture_refs = stl::make_vector<TextureRef>(*mem::MemoryManager::get(), mem::MemTag::Logic);
};

class Scene {
  public:
	static stl::result<Scene> deserialize(const stl::tmp_tstring &path);

  private:
	stl::tvector<LayerIndex> m_LayerIndices = stl::make_vector<LayerIndex>(*mem::MemoryManager::get(), mem::MemTag::Logic);
	stl::tvector<Tilemap> m_Tilemaps = stl::make_vector<Tilemap>(*mem::MemoryManager::get(), mem::MemTag::Logic);
};

} // namespace core::gameplay
