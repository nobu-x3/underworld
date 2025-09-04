module;
#include <SDL3/SDL_gpu.h>
#include <cassert>

module core;
import :gpu_buffers;

namespace core::render {

TransferBuffer::ScopedMappedPtr::ScopedMappedPtr(TransferBuffer *buf) : m_Buf(buf) {
	assert(buf);
	m_Data = SDL_MapGPUTransferBuffer(buf->m_Device, buf->m_Handle, false);
}

TransferBuffer::ScopedMappedPtr::~ScopedMappedPtr() {
	if (m_Buf && m_Buf->m_Device && m_Buf->m_Handle) {
		SDL_UnmapGPUTransferBuffer(m_Buf->m_Device, m_Buf->m_Handle);
		m_Data = nullptr;
	}
}

TransferBuffer::ScopedMappedPtr::ScopedMappedPtr(ScopedMappedPtr &&other) : m_Data(other.m_Data), m_Buf(other.m_Buf) {
	other.m_Data = nullptr;
	other.m_Buf = nullptr;
}

TransferBuffer::ScopedMappedPtr &TransferBuffer::ScopedMappedPtr::operator=(ScopedMappedPtr &&other) {
	m_Data = other.m_Data;
	m_Buf = other.m_Buf;
	other.m_Data = nullptr;
	other.m_Buf = nullptr;
	return *this;
}

stl::result<TransferBuffer> TransferBuffer::create(SDL_GPUDevice *device, i32 usage, size_t size) {
	SDL_GPUTransferBufferCreateInfo ci{};
	ci.size = size;
	ci.usage = (SDL_GPUTransferBufferUsage)usage;
	SDL_GPUTransferBuffer *buffer = SDL_CreateGPUTransferBuffer(device, &ci);
	if (!buffer) {
		return stl::make_error<TransferBuffer>("Failed to create transfer buffer.");
	}
	return TransferBuffer(device, buffer);
}

TransferBuffer::TransferBuffer(TransferBuffer &&other) : m_Handle(other.m_Handle), m_Device(other.m_Device) {
	other.m_Handle = nullptr;
	other.m_Device = nullptr;
}

TransferBuffer &TransferBuffer::operator=(TransferBuffer &&other) {
	m_Handle = other.m_Handle;
	m_Device = other.m_Device;
	other.m_Handle = nullptr;
	other.m_Device = nullptr;
	return *this;
}

TransferBuffer::~TransferBuffer() {
	if (m_Device) {
		if (m_Handle) {
			SDL_ReleaseGPUTransferBuffer(m_Device, m_Handle);
			m_Handle = nullptr;
		}
	}
	m_Device = nullptr;
}

TransferBuffer::TransferBuffer(SDL_GPUDevice *device, SDL_GPUTransferBuffer *handle) : m_Device(device), m_Handle(handle) {}

TransferBuffer::ScopedMappedPtr TransferBuffer::map() { return ScopedMappedPtr(this); }

stl::result<GPUBuffer> GPUBuffer::create(SDL_GPUDevice *device, i32 usage, size_t size) {
	SDL_GPUBufferCreateInfo ci{};
	ci.size = size;
	ci.usage = usage;
	SDL_GPUBuffer *buffer = SDL_CreateGPUBuffer(device, &ci);
	if (!buffer) {
		return stl::make_error<GPUBuffer>("Failed to create transfer buffer.");
	}
	return GPUBuffer(device, buffer);
}

GPUBuffer::GPUBuffer(GPUBuffer &&other) : m_Handle(other.m_Handle), m_Device(other.m_Device) {
	other.m_Handle = nullptr;
	other.m_Device = nullptr;
}

GPUBuffer &GPUBuffer::operator=(GPUBuffer &&other) {
	m_Handle = other.m_Handle;
	m_Device = other.m_Device;
	other.m_Handle = nullptr;
	other.m_Device = nullptr;
	return *this;
}

GPUBuffer::~GPUBuffer() {
	if (m_Device) {
		if (m_Handle) {
			SDL_ReleaseGPUBuffer(m_Device, m_Handle);
			m_Handle = nullptr;
		}
	}
	m_Device = nullptr;
}

GPUBuffer::GPUBuffer(SDL_GPUDevice *device, SDL_GPUBuffer *handle) : m_Device(device), m_Handle(handle) {}

} // namespace core::render