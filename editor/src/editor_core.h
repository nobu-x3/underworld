#pragma once

#include <defines.h>
#include <optional>
#include <string>

template <typename T = u32, typename Et = std::string> struct result {
	struct success_tag_t {
		template <typename U, typename E> constexpr operator result<U, E>() const {
			result<U, E> r;
			r._value.emplace(); // default-construct U
			return r;
		}
	};

	constexpr static success_tag_t success{};

	bool has_error() const { return _error.has_value() && !_value.has_value(); }
	bool has_value() const { return !_error.has_value() && _value.has_value(); }

	T value() const { return *_value; }
	const Et &error() const { return *_error; } // return by const ref only

	void value(T &&val) { _value = std::move(val); }
	void error(Et &&err) { _error = std::move(err); }

	T *operator->() { return &*_value; }
	T &operator*() { return *_value; }

	explicit operator bool() const { return has_value(); }

  private:
	std::optional<T> _value = std::nullopt;
	std::optional<Et> _error = std::nullopt;
};

inline result<> make_error(std::string msg) {
	result<> res;
	res.error(std::move(msg));
	return res;
}
