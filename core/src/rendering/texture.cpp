module;
#include "SDL3/SDL_surface.h"
#include <SDL3/SDL.h>
#include <SDL3/SDL_gpu.h>
#include <SDL3_image/SDL_image.h>
#include <stdio.h>

module core;

namespace core::render {

stl::result<SDL_Surface *> Atlas::load_texture(const char *path, u32 channels) {
	SDL_Surface *result = IMG_Load(path);
	if (!result) {
		char msg[256] = "";
		sprintf(msg, "Failed to load image at path %s", path);
		return stl::make_error<SDL_Surface *>(msg);
	}
	SDL_PixelFormat format;
	if (channels == 4) {
		format = SDL_PIXELFORMAT_RGBA32;
	} else {
		char msg[256] = "";
		sprintf(msg, "Unexpected channel count - %d.", channels);
		SDL_DestroySurface(result);
		return stl::make_error<SDL_Surface *>(msg);
	}
	if (result->format != format) {
		SDL_Surface *converted = SDL_ConvertSurface(result, format);
		SDL_DestroySurface(result);
		result = converted;
	}
	return result;
}

stl::result<SDL_Surface *> Atlas::load_texture(char *buffer, u32 size, u32 channels) {
	SDL_IOStream *io = SDL_IOFromMem(buffer, size);
	SDL_Surface *result = IMG_Load_IO(io, 1);
	if (!result) {
		return stl::make_error<SDL_Surface *>("Failed to load image from given buffer");
	}
	SDL_PixelFormat format;
	if (channels == 4) {
		format = SDL_PIXELFORMAT_RGBA32;
	} else {
		char msg[256] = "";
		sprintf(msg, "Unexpected channel count - %d.", channels);
		SDL_DestroySurface(result);
		return stl::make_error<SDL_Surface *>(msg);
	}
	if (result->format != format) {
		SDL_Surface *converted = SDL_ConvertSurface(result, format);
		SDL_DestroySurface(result);
		result = converted;
	}
	return result;
}

Atlas::Atlas(Atlas &&other) noexcept : m_Handle(other.m_Handle), m_Subtextures(stl::move(other.m_Subtextures)) {
	other.m_Handle = nullptr;
	other.m_Subtextures.clear();
}

Atlas &Atlas::operator=(Atlas &&other) noexcept {
	m_Handle = other.m_Handle;
	m_Subtextures = stl::move(other.m_Subtextures);
	other.m_Handle = nullptr;
	other.m_Subtextures.clear();
	return *this;
}

Atlas::Atlas(SDL_Surface *handle, stl::tvector<IRect> &&subtextures) : m_Handle(handle), m_Subtextures(subtextures) {}

Atlas::~Atlas() {
	if (m_Handle)
		SDL_DestroySurface(m_Handle);
	m_Handle = nullptr;
}

} // namespace core::render