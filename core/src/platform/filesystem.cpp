module;
#include <mutex>
#include <stdexcept>
#include <SDL3/SDL_filesystem.h>
#include <filesystem>

module core;
import :filesystem;


namespace core::fs {

Filesystem::Filesystem() {
	m_Cache = scan_build();
	g_Instance = this;
}

Filesystem &Filesystem::instance() {
	if (!g_Instance) {
		throw std::runtime_error("Filesystem not initialized.");
	}
	return *g_Instance;
}

const char *Filesystem::get_asset_full_path(const char *asset_name) {
	if (!asset_name)
		return nullptr;
	std::string_view asset_view = asset_name;
	{ // only need to lock when looking up
		std::scoped_lock lk(m_Lock);
		if (auto it = m_Cache.find(asset_view); it != m_Cache.end())
			return it->second.c_str();
	}
	std::string path = find_asset_on_disk(asset_name);
	if (path.empty())
		return nullptr;
	stl::tstring key = stl::make_string(core::mem::MemTag::Filesystem, asset_name);
	stl::tstring value = stl::make_string(core::mem::MemTag::Filesystem, path);
	std::scoped_lock lk(m_Lock);
	auto [it, is_inserted] = m_Cache.emplace(stl::move(key), stl::move(value));
	return it->second.c_str();
}

void Filesystem::rescan() {
	auto new_cache = scan_build();
	std::scoped_lock lock(m_Lock);
	m_Cache.swap(new_cache);
}

stl::tunordered_map<stl::tstring, stl::tstring> Filesystem::scan_build() {
	stl::tunordered_map<stl::tstring, stl::tstring> out = stl::make_unordered_map<stl::tstring, stl::tstring>(core::mem::MemTag::Filesystem);
	namespace fs = std::filesystem;
	fs::path assets_path = fs::current_path() / "assets";
	if (!fs::exists(assets_path)) {
		if (const char *base = SDL_GetBasePath()) {
			assets_path = fs::path(base) / "assets";
			SDL_free((void *)base);
		}
	}
	if (!fs::exists(assets_path))
		return out;
	for (auto it = fs::recursive_directory_iterator(assets_path, fs::directory_options::skip_permission_denied); it != fs::recursive_directory_iterator(); ++it) {
		const auto &p = *it;
		if (!p.is_regular_file())
			continue;
		std::string full = p.path().lexically_normal().string();
		std::string fname = p.path().filename().string();
		std::string rel = fs::relative(p.path(), assets_path).lexically_normal().generic_string();
		out.emplace(stl::make_string(core::mem::MemTag::Filesystem, fname), stl::make_string(core::mem::MemTag::Filesystem, full));
		out.emplace(stl::make_string(core::mem::MemTag::Filesystem, rel), stl::make_string(core::mem::MemTag::Filesystem, full));
	}
	return out;
}

// Try to find an asset on disk right now; returns std::string full path if found, else empty string.
// We return a std::string here as a temporary to convert into stl::tstring; it is not stored long-term.
std::string Filesystem::find_asset_on_disk(const char *asset_name) {
	namespace fs = std::filesystem;
	fs::path assets_path = fs::current_path() / "assets";
	if (!fs::exists(assets_path)) {
		const char *base = SDL_GetBasePath();
		if (base) {
			assets_path = fs::path(base) / "assets";
			SDL_free((void *)base);
		}
	}
	if (!fs::exists(assets_path))
		return {};
	for (auto &p : fs::recursive_directory_iterator(assets_path)) {
		if (!p.is_regular_file())
			continue;
		// Match against filename only
		if (p.path().filename() == asset_name)
			return p.path().lexically_normal().string();
		// Match against relative path
		auto rel = fs::relative(p.path(), assets_path).lexically_normal();
		if (rel == asset_name)
			return p.path().lexically_normal().string();
	}
	return {};
}

} // namespace core::fs