module;
#include "SDL3/SDL_surface.h"
#include <SDL3/SDL.h>
#include <SDL3/SDL_gpu.h>
#include <SDL3_image/SDL_image.h>
#include <stdio.h>
#include <filesystem>

module core;

namespace core::render {

stl::result<SDL_Surface *> Atlas::load_img(const char *path, u32 channels) {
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

stl::result<SDL_Surface *> Atlas::load_img(char *buffer, u32 size, u32 channels) {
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

#define ATLAS_MAGIC 0x41544C53 // "ATLS"
#define ATLAS_VERSION 1

#pragma pack(push, 1)
typedef struct {
	u32 magic;
	u16 version;
	u16 texture_count;
	u32 rect_count;
	u32 png_size;
} AtlasFileHeader;
#pragma pack(pop)

stl::result<Atlas> Atlas::load(const char *path) {
    if (!std::filesystem::exists(path)) 
    {
        char msg[256] = "";
        sprintf(msg, "File at path %s does not exist.", path);
		return stl::make_error<Atlas>(msg);
	}
	std::fstream f{path, std::ios::in | std::ios::binary};
	stl::datastream stream{f, *core::mem::MemoryManager::get(), stl::Endian::Little};
    AtlasFileHeader header;
    stream.read_bytes(&header, sizeof(AtlasFileHeader));
    if(header.magic != ATLAS_MAGIC) {
        char msg[256] = "";
        sprintf(msg, "Atlas at path %s has broken format - magic incorrect.", path);
        return stl::make_error<Atlas>(msg);
    }
    if(header.version != ATLAS_VERSION) {
        char msg[256] = "";
        sprintf(msg, "Atlas at path %s is outdated.", path);
        return stl::make_error<Atlas>(msg);
    }
    for(u16 i = 0; i < header.texture_count; ++i) {
        stl::tmp_tstring texture_rel_path; // not used, so just rolling over
        stream >> texture_rel_path;
    }
    stl::tvector<IRect> rects = stl::make_vector<IRect>(mem::MemTag::Render);
    rects.reserve(header.rect_count);
    for(u32 i = 0; i < header.rect_count; ++i) {
        IRect rect;
        stream.read_bytes(&rect, sizeof(IRect));
        rects.push_back(rect);
    }
    SDL_Surface* surface = nullptr;
    if(header.png_size > 0) {
        char *img_buffer = (char*)alloca(sizeof(char) * header.png_size);
        stream.read_bytes(img_buffer, header.png_size * sizeof(char));
        stl::result<SDL_Surface*> res = Atlas::load_img(img_buffer, header.png_size, 4);
        if(!res) {
            return stl::make_error<Atlas>(res.error());
        }
        surface = *res;
    }
    Atlas atlas {surface, stl::move(rects)};
    return stl::move(atlas);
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