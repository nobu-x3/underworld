module;
#include <SDL3/SDL.h>
#include <SDL3/SDL_gpu.h>
#include <SDL3/SDL_video.h>
#include <cassert>
#include <cstdlib>
#include <string_view>

module core;
import :render_context;
import :logger;
import :utils;
import :types;

namespace core::render {

struct TilemapInstanceData {
	mat3 transform;
	f32 pad[3];
	float texu, texv, texw, texh;
	Color color;
};

stl::result<SceneRenderData> SceneRenderData::load(SDL_GPUDevice *device, SDL_Window *window, std::string_view vtx_shader_path, std::string_view frag_shader_path,
												   const gameplay::Scene &gameplay_scene) {
	core::render::ShaderInputConfig vtx_shader_cfg{vtx_shader_path, SDL_GPU_SHADERSTAGE_VERTEX, SDL_GPU_SHADERFORMAT_SPIRV, 0, 1, 1, 0};
	stl::result<Shader> vtx_res = Shader::load(device, vtx_shader_cfg);
	if (!vtx_res)
		return stl::make_error<SceneRenderData>(vtx_res.error());
	core::render::ShaderInputConfig frag_shader_cfg{frag_shader_path, SDL_GPU_SHADERSTAGE_FRAGMENT, SDL_GPU_SHADERFORMAT_SPIRV, 1, 0, 0, 0};
	stl::result<Shader> frag_res = Shader::load(device, frag_shader_cfg);
	if (!frag_res)
		return stl::make_error<SceneRenderData>(frag_res.error());
	SDL_GPUColorTargetDescription color_target_descriptions[] = {{.format = SDL_GetGPUSwapchainTextureFormat(device, window),
																  .blend_state = {
																	  .src_color_blendfactor = SDL_GPU_BLENDFACTOR_SRC_ALPHA,
																	  .dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA,
																	  .color_blend_op = SDL_GPU_BLENDOP_ADD,
																	  .src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_SRC_ALPHA,
																	  .dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA,
																	  .alpha_blend_op = SDL_GPU_BLENDOP_ADD,
																	  .enable_blend = true,
																  }}};
	SDL_GPUGraphicsPipelineCreateInfo ci = {
		.vertex_shader = vtx_res->handle(),
		.fragment_shader = frag_res->handle(),
		.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST,
		.rasterizer_state =
			{
				.fill_mode = SDL_GPU_FILLMODE_FILL,
			},
		.depth_stencil_state =
			{
				.compare_op = SDL_GPU_COMPAREOP_LESS,
				.enable_depth_test = false,
			},
		.target_info =
			{
				.color_target_descriptions = color_target_descriptions,
				.num_color_targets = 1,
			},
	};
	SDL_GPUGraphicsPipeline *gfx_pipeline = SDL_CreateGPUGraphicsPipeline(device, &ci);
	if (!gfx_pipeline) {
		return stl::make_error<SceneRenderData>("Failed to create graphics pipeline with given parameters.");
	}
	const auto &tilemaps_gameplay = gameplay_scene.tilemaps();
	stl::tvector<TilemapGPUData> tilemaps_gpu = stl::make_vector<TilemapGPUData>(mem::MemTag::Render);
	tilemaps_gpu.reserve(tilemaps_gameplay.size());
	SDL_GPUCommandBuffer *cmdbuf = SDL_AcquireGPUCommandBuffer(device);
	if (!cmdbuf) {
		return stl::make_error<SceneRenderData>("Failed to acquire command buffer.");
	}
	DeferredBlock _{[=]() { SDL_SubmitGPUCommandBuffer(cmdbuf); }};
	for (auto &&index : gameplay_scene.indices()) {
		switch (index.type) {
		case gameplay::ELayerType::Tilemap: {
			const gameplay::Tilemap &gp_tilemap = tilemaps_gameplay[index.index];
			u32 sprite_count = gp_tilemap.texture_refs.size();
			const render::Atlas &atlas = gameplay_scene.atlas_registry().map.at(gp_tilemap.atlas_hash);
			stl::result<Texture> texture_res = Texture::load(device, atlas.handle(), cmdbuf, SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM);
			if (!texture_res) {
				return stl::make_error<SceneRenderData>(texture_res.error());
			}
			stl::result<TransferBuffer> transform_transfer_buffer_res =
				TransferBuffer::create(device, SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD, sizeof(TilemapInstanceData) * sprite_count);
			if (!transform_transfer_buffer_res) {
				return stl::make_error<SceneRenderData>(transform_transfer_buffer_res.error());
			}
			stl::result<GPUBuffer> transform_ro_buffer_res = GPUBuffer::create(device, SDL_GPU_BUFFERUSAGE_GRAPHICS_STORAGE_READ, sizeof(TilemapInstanceData) * sprite_count);
			if (!transform_ro_buffer_res) {
				return stl::make_error<SceneRenderData>(transform_ro_buffer_res.error());
			}
			tilemaps_gpu.emplace_back(stl::move(*texture_res), stl::move(*transform_transfer_buffer_res), stl::move(*transform_ro_buffer_res), sprite_count);

		} break;
		case gameplay::ELayerType::Logic:
			break;
		}
	}
	stl::tvector<gameplay::LayerIndex> indices = stl::make_vector<gameplay::LayerIndex>(mem::MemTag::Render);
	indices.reserve(gameplay_scene.indices().size());
	for (auto &&index : gameplay_scene.indices()) {
		indices.push_back(index);
	}
	SceneRenderData scene_data{device, gfx_pipeline, stl::move(tilemaps_gpu), stl::move(indices)};
	scene_data.upload_tilemap_transforms(cmdbuf, gameplay_scene);
	return stl::move(scene_data);
}

stl::result<> SceneRenderData::upload_tilemap_transforms(SDL_GPUCommandBuffer *cmdbuf, const gameplay::Scene &scene) {
	const stl::tvector<gameplay::Tilemap> &gp_tilemaps = scene.tilemaps();
	SDL_GPUCopyPass *copy_pass = SDL_BeginGPUCopyPass(cmdbuf);
	DeferredBlock _{[=]() { SDL_EndGPUCopyPass(copy_pass); }};
	for (int i = 0; i < gp_tilemaps.size(); ++i) {
		assert(gp_tilemaps.size() > i);
		TilemapGPUData &gpu_data = m_Tilemaps[i];
		const gameplay::Tilemap &cpu_data = gp_tilemaps[i];
		TransferBuffer::ScopedMappedPtr instance = gpu_data.transform_transfer_data_buffer.map();
		TilemapInstanceData *data = reinterpret_cast<TilemapInstanceData *>(instance.data());
		assert(scene.atlas_registry().map.contains(cpu_data.atlas_hash));
		const Atlas &atlas = scene.atlas_registry().map.at(cpu_data.atlas_hash);
		for (int j = 0; j < cpu_data.texture_refs.size(); ++j) {
			const TextureRef &texture_ref = cpu_data.texture_refs[j];
			IRect rect = atlas.subtextures()[texture_ref.subtexture_index];
			mat3 transform = mat3::from_trs((vec2){static_cast<f32>(texture_ref.position.x), static_cast<f32>(texture_ref.position.y)}, to_rad(0.f),
											(vec2){static_cast<f32>(rect.width), static_cast<f32>(rect.height)});
			data[j].transform = transform;
			data[j].texw = rect.width / (f32)atlas.handle()->w;
			data[j].texh = rect.height / (f32)atlas.handle()->h;
			data[j].texu = rect.x / (f32)atlas.handle()->w;
			data[j].texv = rect.y / (f32)atlas.handle()->h;
			data[j].color.r = 1.0f;
			data[j].color.g = 1.0f;
			data[j].color.b = 1.0f;
			data[j].color.a = 1.0f;
		}
		SDL_GPUTransferBufferLocation loc{
			.transfer_buffer = gpu_data.transform_transfer_data_buffer.handle(),
			.offset = 0,
		};
		SDL_GPUBufferRegion region{
			.buffer = gpu_data.transform_ro_buffer.handle(),
			.offset = 0,
			.size = static_cast<u32>(sizeof(TilemapInstanceData) * cpu_data.texture_refs.size()),
		};
		SDL_UploadToGPUBuffer(copy_pass, &loc, &region, false);
	}
	return stl::result_success();
}

SceneRenderData::SceneRenderData(SDL_GPUDevice *device, SDL_GPUGraphicsPipeline *gfx_pipeline, stl::tvector<TilemapGPUData> &&tilemaps,
								 stl::tvector<gameplay::LayerIndex> &&indices)
	: m_Device(device), m_GfxPipeline(gfx_pipeline), m_Tilemaps(stl::move(tilemaps)), m_Indices(stl::move(indices)) {}

SceneRenderData::SceneRenderData(SceneRenderData &&other) noexcept : m_Device(other.m_Device), m_GfxPipeline(other.m_GfxPipeline) {
	m_Tilemaps.swap(other.m_Tilemaps);
	m_Indices.swap(other.m_Indices);
	other.m_Device = nullptr;
	other.m_GfxPipeline = nullptr;
}
SceneRenderData &SceneRenderData::operator=(SceneRenderData &&other) noexcept {
	m_Device = other.m_Device;
	m_GfxPipeline = other.m_GfxPipeline;
	m_Tilemaps.swap(other.m_Tilemaps);
	m_Indices.swap(other.m_Indices);
	other.m_Device = nullptr;
	other.m_GfxPipeline = nullptr;
	return *this;
}

SceneRenderData::~SceneRenderData() {
	if (m_Device && m_GfxPipeline) {
		SDL_ReleaseGPUGraphicsPipeline(m_Device, m_GfxPipeline);
	}
	m_GfxPipeline = nullptr;
	m_Device = nullptr;
}

RenderContext::RenderContext(Window *window)
	: m_Window(window->handle()), m_Device(SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV | SDL_GPU_SHADERFORMAT_DXIL | SDL_GPU_SHADERFORMAT_MSL, true, NULL)) {
	assert(window);
	if (!m_Window) {
		Logger::Fatal("Failed to get the window handle");
		std::abort();
	}
	if (!m_Device) {
		Logger::Fatal("Failed to create a GPU device.");
		std::abort();
	}
	if (!SDL_ClaimWindowForGPUDevice(m_Device, m_Window)) {
		Logger::Fatal("Could not claim the window for GPU device.");
		std::abort();
	}
	SDL_GPUPresentMode present_mode = SDL_GPU_PRESENTMODE_VSYNC;
	if (SDL_WindowSupportsGPUPresentMode(m_Device, m_Window, SDL_GPU_PRESENTMODE_IMMEDIATE)) {
		present_mode = SDL_GPU_PRESENTMODE_IMMEDIATE;
	} else if (SDL_WindowSupportsGPUPresentMode(m_Device, m_Window, SDL_GPU_PRESENTMODE_MAILBOX)) {
		present_mode = SDL_GPU_PRESENTMODE_MAILBOX;
	}
	SDL_SetGPUSwapchainParameters(m_Device, m_Window, SDL_GPU_SWAPCHAINCOMPOSITION_SDR, present_mode);
	rebuild_viewport();
}

RenderContext::~RenderContext() {
	if (m_Device) {
		SDL_WaitForGPUIdle(m_Device);
		SDL_ReleaseWindowFromGPUDevice(m_Device, m_Window);
		SDL_DestroyGPUDevice(m_Device);
		m_Device = nullptr;
	}
}

stl::result<> RenderContext::rebuild_viewport() {
	assert(m_Window);
	if (!m_Window) {
		return stl::make_error("Window is unavailable.");
	}
	int w, h;
	if (!SDL_GetWindowSize(m_Window, &w, &h)) {
		return stl::make_error("Failed to retrieve window size.");
	}
	int x, y;
	// if (!SDL_GetWindowPosition(m_Window, &x, &y)) {
	// 	return stl::make_error("Failed to retrieve window position.");
	// }
	x = 0, y = 0;
	m_Viewport = {static_cast<f32>(x), static_cast<f32>(y), static_cast<f32>(w), static_cast<f32>(h), 0.0f, 1.f};
	return stl::result_success();
}

struct CmdBuf {
	SDL_GPUCommandBuffer *cmdbuf{nullptr};
	~CmdBuf() {
		if (cmdbuf) {
			SDL_SubmitGPUCommandBuffer(cmdbuf);
			cmdbuf = nullptr;
		}
	}
	operator SDL_GPUCommandBuffer *() const { return cmdbuf; }
};

struct RenderPass {
	SDL_GPURenderPass *pass;
	~RenderPass() {
		if (pass) {
			SDL_EndGPURenderPass(pass);
			pass = nullptr;
		}
	}
	operator SDL_GPURenderPass *() const { return pass; }
};

stl::result<> RenderContext::draw(SceneRenderData &render_data) {
	assert(m_Device);
	if (!m_Device) {
		return stl::make_error("GPU Device is null.");
	}
	mat4 camera_matrix = mat4::create_ortho_off_center(0, m_Viewport.w, m_Viewport.h, 0, 0, -1);
	CmdBuf cmdbuf{SDL_AcquireGPUCommandBuffer(m_Device)};
	assert(cmdbuf.cmdbuf);
	if (!cmdbuf.cmdbuf) {
		return stl::make_error("Could not acquire command buffer.");
	}
	SDL_GPUTexture *swapchain_texture{nullptr};
	if (!SDL_WaitAndAcquireGPUSwapchainTexture(cmdbuf, m_Window, &swapchain_texture, nullptr, nullptr)) {
		return stl::make_error("Could not acquire swapchain texture.");
	}
	SDL_GPUColorTargetInfo color_target_info{
		.texture = swapchain_texture, .clear_color = {0.3f, 0.4f, 0.5f, 1.0f}, .load_op = SDL_GPU_LOADOP_CLEAR, .store_op = SDL_GPU_STOREOP_STORE};
	RenderPass pass{SDL_BeginGPURenderPass(cmdbuf, &color_target_info, 1, nullptr)};
	if (!pass.pass) {
		return stl::make_error("Could not begin render pass.");
	}
	SDL_SetGPUViewport(pass.pass, (SDL_GPUViewport *)&m_Viewport);
	SDL_BindGPUGraphicsPipeline(pass.pass, render_data.gfx_pipeline());
	for (auto &&index : render_data.indices()) {
		switch (index.type) {
		case gameplay::ELayerType::Tilemap: {
			TilemapGPUData &gpu_data = render_data.tilemaps()[index.index];
			SDL_GPUBuffer *transform_buffer = gpu_data.transform_ro_buffer.handle();
			SDL_BindGPUVertexStorageBuffers(pass, 0, &transform_buffer, 1);
			SDL_GPUTextureSamplerBinding sampler_binding{
				.texture = gpu_data.texture.texture(),
				.sampler = gpu_data.texture.sampler(),
			};
			SDL_BindGPUFragmentSamplers(pass, 0, &sampler_binding, 1);
			SDL_PushGPUVertexUniformData(cmdbuf, 0, &camera_matrix, sizeof(mat4));
			u32 sprite_count = gpu_data.texture_count;
			SDL_DrawGPUPrimitives(pass, 6 * sprite_count, 1, 0, 0);
		} break;
		case gameplay::ELayerType::Logic: {
		} break;
		}
	}
	return stl::result_success();
}

} // namespace core::render
