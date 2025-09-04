module;
struct SDL_GPUDevice;
struct SDL_GPUTransferBuffer;

export module core:gpu_buffers;
export import :result;
export import :types;

export namespace core::render {

class TransferBuffer {
  public:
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

class GPUBuffer {};

} // namespace core::render