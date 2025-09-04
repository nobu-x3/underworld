module;

export module core:scene;

export import :types;
export import :vector;
export import :memory;
export import :string;
export import :result;
export import :datastream;
export import :unordered_map;
export import :texture;

export namespace core::gameplay {
enum class ELayerType { Logic, Tilemap };

struct LayerIndex {
	u32 index;
	ELayerType type;
	LayerIndex(u32 ind, ELayerType t) : index(ind), type(t) {}
};

struct AtlasRegistry {
	stl::unordered_map<u64, render::Atlas> map;
};

struct Tilemap {
	u64 atlas_hash = 0;
	stl::tvector<TextureRef> texture_refs = stl::make_vector<TextureRef>(mem::MemTag::Logic);
	[[nodiscard]] static stl::result<Tilemap> deserialize(stl::datastream &stream, AtlasRegistry &atlas_reg);
};

class Scene {
  public:
	static stl::result<Scene> deserialize(const stl::tmp_tstring &path);
	const stl::tvector<LayerIndex> &indices() const { return m_LayerIndices; }
	const stl::tvector<Tilemap> &tilemaps() const { return m_Tilemaps; }
	const AtlasRegistry &atlas_registry() const { return m_AtlasReg; }

  private:
	AtlasRegistry m_AtlasReg;
	stl::tvector<LayerIndex> m_LayerIndices = stl::make_vector<LayerIndex>(mem::MemTag::Logic);
	stl::tvector<Tilemap> m_Tilemaps = stl::make_vector<Tilemap>(mem::MemTag::Logic);
};

} // namespace core::gameplay
