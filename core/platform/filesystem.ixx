module;
#include <mutex>
#include <string>

export module core:filesystem;
export import :string;
export import :unordered_map;
export import :memory;
export namespace core::fs {

class Filesystem {
  public:
	Filesystem();
	static Filesystem &instance();

	const char *get_asset_full_path(const char *asset_name);

	void rescan();

  private:
	stl::tunordered_map<stl::tstring, stl::tstring> scan_build();

	// Try to find an asset on disk right now; returns std::string full path if found, else empty string.
	// We return a std::string here as a temporary to convert into stl::tstring; it is not stored long-term.
	std::string find_asset_on_disk(const char *asset_name);

  private:
	std::mutex m_Lock;
	stl::tunordered_map<stl::tstring, stl::tstring> m_Cache = stl::make_unordered_map<stl::tstring, stl::tstring>(mem::MemTag::Filesystem);

	inline static Filesystem *g_Instance = nullptr;
};

} // namespace core::fs
