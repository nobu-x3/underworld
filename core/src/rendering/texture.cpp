module;
#include "SDL3/SDL_surface.h"
#include <SDL3/SDL.h>
#include <SDL3/SDL_gpu.h>
#include <SDL3_image/SDL_image.h>
#include <cstring>
#include <filesystem>
#include <stdio.h>

module core;
import :gpu_buffers;

namespace core::render {

stl::result<Texture> Texture::load(SDL_GPUDevice *device, const SDL_Surface *img, SDL_GPUCommandBuffer *cmdbuf, SDL_GPUTextureFormat format) {
	stl::result<TransferBuffer> texture_transfer_buffer_res = TransferBuffer::create(device, SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD, static_cast<u32>(img->w * img->h * 4));
	if (!texture_transfer_buffer_res) {
		return stl::make_error<Texture>(texture_transfer_buffer_res.error());
	}
	{
		TransferBuffer::ScopedMappedPtr texture_transfer_ptr = texture_transfer_buffer_res->map();
		std::memcpy(texture_transfer_ptr.data(), img->pixels, img->w * img->h * 4);
	}
	SDL_GPUTextureCreateInfo texture_ci{
		.type = SDL_GPU_TEXTURETYPE_2D,
		.format = format,
		.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER,
		.width = static_cast<u32>(img->w),
		.height = static_cast<u32>(img->h),
		.layer_count_or_depth = 1,
		.num_levels = 1,
	};
	SDL_GPUTexture *texture = SDL_CreateGPUTexture(device, &texture_ci);
	if (!texture) {
		return stl::make_error<Texture>("Failed to create GPU Texture.");
	}
	SDL_GPUSamplerCreateInfo sampler_ci{.min_filter = SDL_GPU_FILTER_NEAREST,
										.mag_filter = SDL_GPU_FILTER_NEAREST,
										.mipmap_mode = SDL_GPU_SAMPLERMIPMAPMODE_NEAREST,
										.address_mode_u = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE,
										.address_mode_v = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE,
										.address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE,
										.compare_op = SDL_GPU_COMPAREOP_ALWAYS};
	SDL_GPUSampler *sampler = SDL_CreateGPUSampler(device, &sampler_ci);
	if (!sampler) {
		SDL_ReleaseGPUTexture(device, texture);
		return stl::make_error<Texture>("Failed to create GPU Sampler.");
	}
	SDL_GPUCopyPass *copy_pass = SDL_BeginGPUCopyPass(cmdbuf);
	if (!copy_pass) {
		return stl::make_error<Texture>("Failed to create copy pass to upload the texture.");
	}
	SDL_GPUTextureTransferInfo texture_transfer_info{
		.transfer_buffer = texture_transfer_buffer_res->handle(), .offset = 0, /* Zeroes out the rest */
	};
	SDL_GPUTextureRegion texture_region{.texture = texture, .w = static_cast<u32>(img->w), .h = static_cast<u32>(img->h), .d = 1};
	SDL_UploadToGPUTexture(copy_pass, &texture_transfer_info, &texture_region, false);
	SDL_EndGPUCopyPass(copy_pass);
	return stl::move(Texture(texture, sampler, device));
}

Texture::Texture(SDL_GPUTexture *texture, SDL_GPUSampler *sampler, SDL_GPUDevice *device) : m_Texture(texture), m_Sampler(sampler), m_Device(device) {}

Texture::Texture(Texture &&other) noexcept : m_Texture(other.m_Texture), m_Sampler(other.m_Sampler), m_Device(other.m_Device) {
	other.m_Texture = nullptr;
	other.m_Sampler = nullptr;
	other.m_Device = nullptr;
}

Texture &Texture::operator=(Texture &&other) noexcept {
	m_Texture = other.m_Texture;
	m_Sampler = other.m_Sampler;
	m_Device = other.m_Device;
	other.m_Texture = nullptr;
	other.m_Sampler = nullptr;
	other.m_Device = nullptr;
	return *this;
}

Texture::~Texture() {
	if (m_Device) {
		if (m_Texture) {
			SDL_ReleaseGPUTexture(m_Device, m_Texture);
			m_Texture = nullptr;
		}
		if (m_Sampler) {
			SDL_ReleaseGPUSampler(m_Device, m_Sampler);
			m_Sampler = nullptr;
		}
	}
	m_Device = nullptr;
}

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
	if (!std::filesystem::exists(path)) {
		char msg[256] = "";
		sprintf(msg, "File at path %s does not exist.", path);
		return stl::make_error<Atlas>(msg);
	}
	std::fstream f{path, std::ios::in | std::ios::binary};
	stl::datastream stream{f, *core::mem::MemoryManager::get(), stl::Endian::Little};
	AtlasFileHeader header;
	stream.read_bytes(&header, sizeof(AtlasFileHeader));
	if (header.magic != ATLAS_MAGIC) {
		char msg[256] = "";
		sprintf(msg, "Atlas at path %s has broken format - magic incorrect.", path);
		return stl::make_error<Atlas>(msg);
	}
	if (header.version != ATLAS_VERSION) {
		char msg[256] = "";
		sprintf(msg, "Atlas at path %s is outdated.", path);
		return stl::make_error<Atlas>(msg);
	}
	for (u16 i = 0; i < header.texture_count; ++i) {
		stl::tmp_tstring texture_rel_path; // not used, so just rolling over
		stream >> texture_rel_path;
	}
	stl::tvector<IRect> rects = stl::make_vector<IRect>(mem::MemTag::Render);
	rects.reserve(header.rect_count);
	for (u32 i = 0; i < header.rect_count; ++i) {
		IRect rect;
		stream.read_bytes(&rect, sizeof(IRect));
		rects.push_back(rect);
	}
	SDL_Surface *surface = nullptr;
	if (header.png_size > 0) {
		char *img_buffer = (char *)alloca(sizeof(char) * header.png_size);
		stream.read_bytes(img_buffer, header.png_size * sizeof(char));
		stl::result<SDL_Surface *> res = Atlas::load_img(img_buffer, header.png_size, 4);
		if (!res) {
			return stl::make_error<Atlas>(res.error());
		}
		surface = *res;
	}
	Atlas atlas{surface, stl::move(rects)};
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