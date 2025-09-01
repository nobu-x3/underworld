module;
#include <filesystem>
#include <fstream>

module core;

import :scene;
import :datastream;
import :logger;

namespace core::gameplay {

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
	stl::datastream stream{f, *core::mem::MemoryManager::get()};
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
	Scene scene{};
	return scene;
}

} // namespace core::gameplay
