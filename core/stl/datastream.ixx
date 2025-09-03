module;
#include <bit>
#include <cstring>
#include <fstream>
#include <istream>
#include <ostream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>

export module core:datastream;
export import :types;
export import :memory;
export import :allocators;
export import :vector;
export import :string;

export namespace stl {

enum class Endian : uint8_t { Little = 0, Big = 1 };
constexpr Endian host_endian() noexcept { return std::endian::native == std::endian::little ? Endian::Little : Endian::Big; }

template <typename T> inline std::enable_if_t<std::is_integral_v<T> || std::is_floating_point_v<T>, T> _convert_endian_if_needed(T v, Endian from, Endian to) noexcept {
	if (from == to)
		return v;
	using U = std::make_unsigned_t<std::remove_cv_t<std::remove_reference_t<T>>>;
	static_assert(sizeof(U) == sizeof(T), "size mismatch");
	U u;
	std::memcpy(&u, &v, sizeof(U));
	U swapped = 0;
	for (size_t i = 0; i < sizeof(U); ++i) {
		swapped = (swapped << 8) | ((u >> (8 * i)) & static_cast<U>(0xFF));
	}
	T out;
	std::memcpy(&out, &swapped, sizeof(U));
	return out;
}

// ---------- datastream (Temp-only) ----------
class datastream {
  public:
	enum class mode { read, write };

	// Default constructor: requires a global MemoryManager to exist.
	// The internal buffer and any returned tstrings/tvectors will be allocated from MemTag::Temp.
	explicit datastream(Endian stream_endian = host_endian())
		: mm_(core::mem::MemoryManager::get()), tag_(core::mem::MemTag::Temp), arena_(nullptr), endian_(stream_endian), pos_(0) {
		if (!mm_)
			throw std::runtime_error("datastream requires a global MemoryManager (MemoryManager::Get())");
		arena_ = &mm_->arena(tag_);
		buffer_ = tvector<u8, core::mem::TempAllocator<u8>>(core::mem::TempAllocator<u8>(arena_));
		mode_ = mode::write;
	}

	datastream(core::mem::MemoryManager &mm, Endian stream_endian = host_endian())
		: mm_(&mm), tag_(core::mem::MemTag::Temp), arena_(&mm.arena(tag_)), endian_(stream_endian), pos_(0) {
		buffer_ = tvector<u8, core::mem::TempAllocator<u8>>(core::mem::TempAllocator<u8>(arena_));
		mode_ = mode::write;
	}

	datastream(std::istream &is, core::mem::MemoryManager &mm, Endian stream_endian = host_endian())
		: mm_(&mm), tag_(core::mem::MemTag::Temp), arena_(&mm.arena(tag_)), endian_(stream_endian), pos_(0) {
		buffer_ = tvector<u8, core::mem::TempAllocator<u8>>(core::mem::TempAllocator<u8>(arena_));
		mode_ = mode::read;
		load_from_stream(is);
	}

	datastream(std::FILE *f, core::mem::MemoryManager &mm, Endian stream_endian = host_endian())
		: mm_(&mm), tag_(core::mem::MemTag::Temp), arena_(&mm.arena(tag_)), endian_(stream_endian), pos_(0) {
		if (!f) {
			throw std::invalid_argument("datastream: null FILE*");
		}
		buffer_ = tvector<u8, core::mem::TempAllocator<u8>>(core::mem::TempAllocator<u8>(arena_));
		mode_ = mode::read;
		load_from_file(f);
	}

	datastream(std::fstream &fs, core::mem::MemoryManager &mm, Endian stream_endian = host_endian())
		: mm_(&mm), tag_(core::mem::MemTag::Temp), arena_(&mm.arena(tag_)), endian_(stream_endian), pos_(0) {
		if (!fs.is_open()) {
			throw std::invalid_argument("datastream: unopened fstream");
		}
		buffer_ = tvector<u8, core::mem::TempAllocator<u8>>(core::mem::TempAllocator<u8>(arena_));
		mode_ = mode::read;
		load_from_fstream(fs);
	}

	template <typename T>
		requires std::is_arithmetic_v<T>
	datastream &operator<<(T value) {
		return write_arith<T>(value);
	}

	template <typename T>
		requires std::is_arithmetic_v<T>
	datastream &operator>>(T &value) {
		return read_arith<T>(value);
	}

	// Enums (serialize underlying type)
	template <typename E>
		requires std::is_enum_v<E>
	datastream &operator<<(E value) {
		using U = std::underlying_type_t<E>;
		return write_arith<U>(static_cast<U>(value));
	}

	template <typename E>
		requires std::is_enum_v<E>
	datastream &operator>>(E &value) {
		using U = std::underlying_type_t<E>;
		U tmp{};
		read_arith<U>(tmp);
		value = static_cast<E>(tmp);
		return *this;
	}

	// std::string / string_view
	datastream &operator<<(std::string_view s) { return write_string(s); }
	datastream &operator<<(const std::string &s) { return write_string(std::string_view(s)); }
	datastream &operator>>(std::string &s) {
		s = read_string();
		return *this;
	}

	// Temp-backed tstring (tmp_tstring)
	datastream &operator>>(stl::tmp_tstring &s) {
		auto tmp = read_tstring(); // returns tmp_tstring allocated in Temp arena
		s = std::move(tmp);		   // move-assign (same type/allocator)
		return *this;
	}

	datastream &operator<<(const stl::tmp_tstring &s) { return write_string(std::string_view(s.data(), s.size())); }

	// std::vector<T> (trivially-copyable)
	template <typename T>
		requires std::is_trivially_copyable_v<T>
	datastream &operator<<(const std::vector<T> &v) {
		return write_vector<T>(v);
	}

	template <typename T>
		requires std::is_trivially_copyable_v<T>
	datastream &operator>>(std::vector<T> &v) {
		v = read_vector<T>();
		return *this;
	}

	// tvector<T> (Temp-backed, trivially-copyable)
	template <typename T>
		requires std::is_trivially_copyable_v<T>
	datastream &operator>>(tvector<T> &v) {
		auto tmp = read_tvector<T>();
		v = std::move(tmp);
		return *this;
	}
	
	template <typename T>
		requires std::is_trivially_copyable_v<T>
	datastream &operator<<(const tvector<T> &v) {
		u64 len = static_cast<u64>(v.size());
		write_arith(len);
		if (!v.empty())
			write_bytes(v.data(), sizeof(T) * v.size());
		return *this;
	}

	void seek(size_t p) {
		if (p > buffer_.size())
			throw std::out_of_range("seek out of range");
		pos_ = p;
	}
	size_t tell() const noexcept { return pos_; }
	size_t size() const noexcept { return buffer_.size(); }
	Endian stream_endian() const noexcept { return endian_; }
	core::mem::MemTag tag() const noexcept { return tag_; }

	// Raw byte operations
	void write_bytes(const void *data, size_t n) {
		ensure_write_mode();
		const u8 *b = reinterpret_cast<const u8 *>(data);
		size_t old = buffer_.size();
		buffer_.insert(buffer_.end(), b, b + n);
		pos_ = old + n;
	}

	void read_bytes(void *out, size_t n) {
		ensure_read_mode();
		if (pos_ + n > buffer_.size())
			throw std::out_of_range("datastream: read past end");
		std::memcpy(out, buffer_.data() + pos_, n);
		pos_ += n;
	}

	void flush_to_stream(std::ostream &os) {
		ensure_write_mode();
		if (!buffer_.empty()) {
			os.write(reinterpret_cast<const char *>(buffer_.data()), static_cast<std::streamsize>(buffer_.size()));
			if (!os)
				throw std::runtime_error("datastream: failed to flush to stream");
		}
	}

	void load_from_file(std::FILE *f) {
		constexpr size_t CHUNK = 1 << 16;
		buffer_.clear();
		std::vector<u8> tmp;
		tmp.resize(CHUNK);
		while (true) {
			size_t got = std::fread(tmp.data(), 1, CHUNK, f);
			if (got > 0) {
				buffer_.insert(buffer_.end(), tmp.data(), tmp.data() + got);
			}
			if (got < CHUNK) {
				if (std::feof(f))
					break;
				if (std::ferror(f)) {
					throw std::runtime_error("datastream: file read error");
				}
			}
		}
		pos_ = 0;
	}

	void load_from_fstream(std::fstream &fs) {
		constexpr size_t CHUNK = 1 << 16;
		buffer_.clear();
		std::vector<u8> tmp;
		tmp.resize(CHUNK);
		while (fs) {
			fs.read(reinterpret_cast<char *>(tmp.data()), CHUNK);
			std::streamsize got = fs.gcount();
			if (got > 0) {
				buffer_.insert(buffer_.end(), tmp.data(), tmp.data() + got);
			}
		}
		pos_ = 0;
	}

	void load_from_stream(std::istream &is) {
		constexpr size_t CHUNK = 1 << 16;
		buffer_.clear();
		std::vector<char> tmp;
		tmp.resize(CHUNK);
		while (is) {
			is.read(tmp.data(), static_cast<std::streamsize>(CHUNK));
			std::streamsize got = is.gcount();
			if (got > 0) {
				const u8 *up = reinterpret_cast<const u8 *>(tmp.data());
				buffer_.insert(buffer_.end(), up, up + static_cast<size_t>(got));
			} else if (is.eof())
				break;
			else if (is.bad() || is.fail()) {
				throw std::runtime_error("datastream: stream error during load");
			}
		}
		pos_ = 0;
	}

	// Primitive serialization (snake_case)
	template <typename T> datastream &write_arith(T value) {
		static_assert(std::is_arithmetic_v<T>, "write_arith supports arithmetic types only");
		ensure_write_mode();
		T out = _convert_endian_if_needed<T>(value, host_endian(), endian_);
		write_bytes(&out, sizeof(T));
		return *this;
	}

	template <typename T> datastream &read_arith(T &value) {
		static_assert(std::is_arithmetic_v<T>, "read_arith supports arithmetic types only");
		ensure_read_mode();
		T tmp;
		read_bytes(&tmp, sizeof(T));
		value = _convert_endian_if_needed<T>(tmp, endian_, host_endian());
		return *this;
	}

	// Strings: store as u32 length (bytes) + raw bytes (no NUL)
	datastream &write_string(std::string_view s) {
		if (s.size() > std::numeric_limits<u32>::max()) {
			throw std::overflow_error("string too large for u32 length prefix");
		}
		u32 len = static_cast<u32>(s.size());
		write_arith(len);
		write_bytes(s.data(), s.size());
		return *this;
	}

	// returns heap std::string (caller can convert to tstring if needed)
	std::string read_string() {
		ensure_read_mode();
		u32 len;
		read_arith(len);
		if (pos_ + len > buffer_.size())
			throw std::out_of_range("read_string overflow");
		std::string out;
		out.assign(reinterpret_cast<const char *>(buffer_.data() + pos_), static_cast<size_t>(len));
		pos_ += len;
		return out;
	}

	stl::tmp_tstring read_tstring() {
		ensure_read_mode();
		u32 len;
		read_arith(len);
		if (pos_ + len > buffer_.size())
			throw std::out_of_range("read_tstring overflow");
		core::mem::TempAllocator<char> a(arena_);
		stl::tmp_tstring out(a);
		out.assign(reinterpret_cast<const char *>(buffer_.data() + pos_), static_cast<size_t>(len));
		pos_ += len;
		return out;
	}

	template <typename T> datastream &write_vector(const std::vector<T> &v) {
		static_assert(std::is_trivially_copyable_v<T>, "write_vector requires trivially-copyable T");
		u64 len = static_cast<u64>(v.size());
		write_arith(len);
		if (!v.empty())
			write_bytes(v.data(), sizeof(T) * v.size());
		return *this;
	}

	template <typename T> std::vector<T> read_vector() {
		static_assert(std::is_trivially_copyable_v<T>, "read_vector requires trivially-copyable T");
		ensure_read_mode();
		u64 len;
		read_arith(len);
		if (len > std::numeric_limits<size_t>::max() / sizeof(T)) {
			throw std::overflow_error("vector length would cause size overflow");
		}
		size_t byte_size = static_cast<size_t>(len * sizeof(T));
		if (pos_ + byte_size > buffer_.size())
			throw std::out_of_range("read_vector overflow");
		std::vector<T> out;
		out.resize(static_cast<size_t>(len));
		std::memcpy(out.data(), buffer_.data() + pos_, static_cast<size_t>(sizeof(T) * len));
		pos_ += static_cast<size_t>(sizeof(T) * len);
		return out;
	}

	template <typename T> tvector<T> read_tvector() {
		static_assert(std::is_trivially_copyable_v<T>, "read_tvector requires trivially-copyable T");
		ensure_read_mode();
		u64 len;
		read_arith(len);
		if (len > std::numeric_limits<size_t>::max() / sizeof(T)) {
			throw std::overflow_error("tvector length would cause size overflow");
		}
		size_t byte_size = static_cast<size_t>(len * sizeof(T));
		if (pos_ + byte_size > buffer_.size())
			throw std::out_of_range("read_tvector overflow");
		core::mem::TempAllocator<T> a(arena_);
		tvector<T> out(a);
		out.reserve(static_cast<size_t>(len));
		const T *src = reinterpret_cast<const T *>(buffer_.data() + pos_);
		out.insert(out.end(), src, src + static_cast<size_t>(len));
		pos_ += static_cast<size_t>(sizeof(T) * len);
		return out;
	}

	// expose temp arena stats for diagnostics
	size_t tag_capacity() const noexcept { return arena_->capacity(); }
	size_t tag_used() const noexcept { return arena_->used(); }
	size_t tag_peak() const noexcept { return arena_->peak(); }

  private:
	void ensure_read_mode() const {
		// reading is allowed on the internal buffer; checks done on read
	}
	void ensure_write_mode() const {
		if (mode_ != mode::write)
			throw std::logic_error("datastream not opened for writing");
	}

	core::mem::MemoryManager *mm_{nullptr};
	core::mem::MemTag tag_;
	core::mem::LinearArena *arena_{nullptr};
	Endian endian_{host_endian()};
	mode mode_{mode::write};
	size_t pos_{0};

	// internal buffer — Temp-backed vector
	std::vector<u8, core::mem::TempAllocator<u8>> buffer_;
};

} // namespace stl
