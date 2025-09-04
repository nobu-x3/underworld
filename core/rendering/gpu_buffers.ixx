module;
struct SDL_GPUDevice;
struct SDL_GPUTransferBuffer;
struct SDL_GPUBuffer;

export module core:gpu_buffers;
export import :result;
export import :types;

export namespace core::render {

class TransferBuffer {
  public:
	// This is actually pretty unsafe, so I might remove this in the future
	class ScopedMappedPtr {
	  public:
		ScopedMappedPtr(TransferBuffer *buf);
		~ScopedMappedPtr();
		ScopedMappedPtr(const ScopedMappedPtr &) = delete;
		ScopedMappedPtr &operator=(const ScopedMappedPtr &) = delete;
		ScopedMappedPtr(ScopedMappedPtr &&other);
		ScopedMappedPtr &operator=(ScopedMappedPtr &&other);

		inline void *data() { return m_Data; }

	  private:
		void *m_Data = nullptr;
		TransferBuffer *m_Buf;
	};

	friend ScopedMappedPtr;

  public:
	static stl::result<TransferBuffer> create(SDL_GPUDevice *device, i32 usage, size_t size);
	TransferBuffer(TransferBuffer &&);
	TransferBuffer &operator=(TransferBuffer &&);
	~TransferBuffer();

	ScopedMappedPtr map();

	inline SDL_GPUTransferBuffer *handle() { return m_Handle; }
	inline const SDL_GPUTransferBuffer *handle() const { return m_Handle; }

	TransferBuffer(const TransferBuffer &) = delete;
	TransferBuffer &operator=(const TransferBuffer &) = delete;

  private:
	TransferBuffer(SDL_GPUDevice *device, SDL_GPUTransferBuffer *handle);

  private:
	SDL_GPUTransferBuffer *m_Handle;
	SDL_GPUDevice *m_Device; // non-owning
};

// GPU Exclusive buffer
class GPUBuffer {
  public:
	static stl::result<GPUBuffer> create(SDL_GPUDevice *device, i32 usage, size_t size);
	GPUBuffer(GPUBuffer &&);
	GPUBuffer &operator=(GPUBuffer &&);
	~GPUBuffer();

	inline SDL_GPUBuffer *handle() { return m_Handle; }
	inline const SDL_GPUBuffer *handle() const { return m_Handle; }

	GPUBuffer(const GPUBuffer &) = delete;
	GPUBuffer &operator=(const GPUBuffer &) = delete;

  private:
	GPUBuffer(SDL_GPUDevice *device, SDL_GPUBuffer *handle);

  private:
	SDL_GPUBuffer *m_Handle;
	SDL_GPUDevice *m_Device; // non-owning
};

} // namespace core::render