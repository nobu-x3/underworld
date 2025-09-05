module;
#include <filesystem>
#include <fstream>

module core;

import :scene;
import :logger;
import :vector;
import :utils;
import :filesystem;

namespace core::gameplay {

constexpr uint64_t fnv1a_64(std::string_view str) {
	uint64_t hash = 14695981039346656037ull; // FNV offset basis
	for (unsigned char c : str) {
		hash ^= c;
		hash *= 1099511628211ull; // FNV prime
	}
	return hash;
}

stl::result<Tilemap> Tilemap::deserialize(stl::datastream &stream, AtlasRegistry &atlas_reg) {
	stl::tmp_tstring atlas_base_path;
	stream >> atlas_base_path;
	stl::tmp_tstring atlas_full_path = fs::Filesystem::instance().get_asset_full_path(atlas_base_path.c_str());
	u64 atlas_hash = fnv1a_64(atlas_full_path);
	if(!atlas_reg.map.contains(atlas_hash)) {
		stl::result<render::Atlas> atlas_res = render::Atlas::load(atlas_full_path.c_str());
		if(!atlas_res) {
			return stl::make_error<Tilemap>(atlas_res.error());
		}
		atlas_reg.map.insert(std::make_pair(atlas_hash, stl::move(*atlas_res)));
	}
	u32 texture_count;
	stream >> texture_count;
	stl::tvector<TextureRef> texture_refs = stl::make_vector<TextureRef>(mem::MemTag::Logic);
	texture_refs.reserve(texture_count);
	for (u32 i = 0; i < texture_count; ++i) {
		stl::tmp_tstring atlas_path;
		stream >> atlas_path;
		TextureRef ref;
		stream >> ref.subtexture_index;
		stream.read_bytes(&ref.position, sizeof(Rect));
		texture_refs.push_back(stl::move(ref));
	}
	Tilemap tilemap{.atlas_hash = atlas_hash, .texture_refs = stl::move(texture_refs)};
	return stl::move(tilemap);
}

#pragma pack(push, 1)
struct SceneHeader {
	u32 magic;
	u16 version;
	u32 layers_size;
};
#pragma pack(pop)

stl::result<Scene> Scene::deserialize(const stl::tmp_tstring &full_path) {
	if (!std::filesystem::exists(full_path)) {
		return stl::make_error<Scene>("File at path " + full_path + " does not exist.");
	}
	std::fstream f{full_path.c_str(), std::ios::in | std::ios::binary};
	stl::datastream stream{f, *core::mem::MemoryManager::get(), stl::Endian::Little};
	SceneHeader header;
	stream.read_bytes(&header, sizeof(SceneHeader));
	if (header.magic != 0x4C564C45) { // "LVLE"
		return stl::make_error<Scene>("Invalid level file format: " + full_path);
	}
	if (header.version != 1) {
		char msg[256] = "";
		sprintf(msg, "Unsupported level version: %d", header.version);
		return stl::make_error<Scene>(msg);
	}
	AtlasRegistry atlas_reg;
	stl::tvector<LayerIndex> layer_indices = stl::make_vector<LayerIndex>(mem::MemTag::Logic);
	layer_indices.reserve(header.layers_size);
	stl::tvector<Tilemap> tilemap_layers = stl::make_vector<Tilemap>(mem::MemTag::Logic);
	for (int i = 0; i < header.layers_size; ++i) {
		ELayerType layer_type;
		stream >> layer_type;
		switch (layer_type) {
		case ELayerType::Tilemap: {
			stl::result<Tilemap> tilemap_res = Tilemap::deserialize(stream, atlas_reg);
			if (!tilemap_res) {
				return stl::make_error<Scene>(stl::move(tilemap_res.error()));
			}
			tilemap_layers.push_back(stl::move(*tilemap_res));
		} break;
		case ELayerType::Logic:
			break;
		}
		layer_indices.emplace_back(i, layer_type);
	}
	Scene scene;
	scene.m_AtlasReg = stl::move(atlas_reg);
	scene.m_LayerIndices = stl::move(layer_indices);
	scene.m_Tilemaps = stl::move(tilemap_layers);
	return stl::move(scene);
}

} // namespace core::gameplay
