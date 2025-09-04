module;
#include <utility>

export module core:utils;

export import :types;
import :functional;

export namespace stl {
using std::forward;
using std::move;
} // namespace stl

export namespace core {
constexpr inline u64 gibibytes(u32 amount) { return ((amount) * 1024ULL * 1024ULL * 1024ULL); }
constexpr inline u64 mebibytes(u32 amount) { return ((amount) * 1024ULL * 1024ULL); }
constexpr inline u64 kibibytes(u32 amount) { return ((amount) * 1024ULL); }
constexpr inline u64 gigabytes(u32 amount) { return ((amount) * 1000ULL * 1000ULL * 1000ULL); }
constexpr inline u64 megabytes(u32 amount) { return ((amount) * 1000ULL * 1000ULL); }
constexpr inline u64 kilobytes(u32 amount) { return ((amount) * 1000ULL); }

constexpr f32 PI = 3.14159265358979323846f;
inline f32 to_rad(f32 degrees) { return degrees * (PI / 180.f); }
inline f32 to_deg(f32 radians) { return radians * (180.f / PI); }

constexpr inline u64 BIT(unsigned x) { return 1ULL << x; }

template <typename Obj, typename MemFn> constexpr auto BIND_EVENT_FN(Obj *obj, MemFn memfn) {
	return [obj, memfn](auto &&...args) -> decltype(auto) { return (obj->*memfn)(stl::forward<decltype(args)>(args)...); };
}

class DeferredBlock {
  public:
	DeferredBlock(stl::function<void(void)> block) : m_Block(block) {}
	~DeferredBlock() { m_Block(); }

  private:
	stl::function<void(void)> m_Block;
};

} // namespace core
