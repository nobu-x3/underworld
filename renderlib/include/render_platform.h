#pragma once

#include "containers/darray.h"
#ifdef __cplusplus
extern "C" {
#endif
#include <SDL3/SDL_gpu.h>

// For now we're just using SDL but making the user use our names makes it easier to switch to alternative in the future

typedef SDL_GPUCommandBuffer GPUCommandBuffer;
typedef SDL_GPUDevice RenderDevice;
typedef SDL_GPUTexture Texture;
typedef SDL_Window RenderWindow;
typedef SDL_GPUShader Shader;
typedef SDL_GPUGraphicsPipelineCreateInfo GraphicsPipelineCreateInfo;
typedef SDL_GPUGraphicsPipeline GraphicsPipeline;
typedef SDL_GPUBufferBinding GPUBufferBinding;
typedef SDL_GPUPrimitiveType PrimitiveType;
typedef SDL_GPURasterizerState RasterizerState;
typedef SDL_GPUMultisampleState MultisampleState;
typedef SDL_GPUDepthStencilState DepthStencileState;
typedef SDL_GPUGraphicsPipelineTargetInfo GraphicsPipelineTargetInfo;
typedef SDL_GPUColorTargetDescription ColorTargetDescription;
typedef SDL_GPUColorTargetInfo ColorTargetInfo;
typedef SDL_GPURenderPass RenderPass;
typedef SDL_GPUDepthStencilTargetInfo DepthStencilTargetInfo;
typedef SDL_GPUViewport Viewport;
typedef SDL_Rect Rect;
typedef SDL_GPUBuffer GPUBuffer;
typedef SDL_GPUTransferBuffer GPUTransferBuffer;
typedef SDL_GPUCopyPass GPUCopyPass;
typedef SDL_GPUTransferBufferLocation GPUTransferBufferLocation;
typedef SDL_GPUBufferRegion GPUBufferRegion;
typedef SDL_Surface Image;
typedef SDL_GPUTextureRegion TextureRegion;
typedef SDL_GPUSampler Sampler;
typedef SDL_GPUTextureSamplerBinding GPUTextureSamplerBinding;

#define BUFFERUSAGE_VERTEX (1u << 0)				/**< Buffer is a vertex buffer. */
#define BUFFERUSAGE_INDEX (1u << 1)					/**< Buffer is an index buffer. */
#define BUFFERUSAGE_INDIRECT (1u << 2)				/**< Buffer is an indirect buffer. */
#define BUFFERUSAGE_GRAPHICS_STORAGE_READ (1u << 3) /**< Buffer supports storage reads in graphics stages. */
#define BUFFERUSAGE_COMPUTE_STORAGE_READ (1u << 4)	/**< Buffer supports storage reads in the compute stage. */
#define BUFFERUSAGE_COMPUTE_STORAGE_WRITE (1u << 5) /**< Buffer supports storage writes in the compute stage. */

typedef struct Color {
	float r;
	float g;
	float b;
	float a;
} Color;

typedef enum EShaderStage { SHADERSTAGE_VERTEX, SHADERSTAGE_FRAGMENT } EShaderStage;

typedef enum EGPUTransferBufferUsage { TRANSFERBUFFERUSAGE_UPLOAD, TRANSFERBUFFERUSAGE_DOWNLOAD } EGPUTransferBufferUsage;

typedef enum EGPUIndexElementSize {
	INDEXELEMENTSIZE_16BIT, /**< The index elements are 16-bit. */
	INDEXELEMENTSIZE_32BIT	/**< The index elements are 32-bit. */
} EGPUIndexElementSize;

typedef enum EGPUPresentMode { PRESENTMODE_VSYNC, PRESENTMODE_IMMEDIATE, PRESENTMODE_MAILBOX } EGPUPresentMode;

/**
 * Specifies the texture format and colorspace of the swapchain textures.
 *
 * SDR will always be supported. Other compositions may not be supported on
 * certain systems.
 *
 * It is recommended to query SDL_WindowSupportsGPUSwapchainComposition after
 * claiming the window if you wish to change the swapchain composition from
 * SDR.
 *
 * - SDR: B8G8R8A8 or R8G8B8A8 swapchain. Pixel values are in sRGB encoding.
 * - SDR_LINEAR: B8G8R8A8_SRGB or R8G8B8A8_SRGB swapchain. Pixel values are
 *   stored in memory in sRGB encoding but accessed in shaders in "linear
 *   sRGB" encoding which is sRGB but with a linear transfer function.
 * - HDR_EXTENDED_LINEAR: R16G16B16A16_FLOAT swapchain. Pixel values are in
 *   extended linear sRGB encoding and permits values outside of the [0, 1]
 *   range.
 * - HDR10_ST2084: A2R10G10B10 or A2B10G10R10 swapchain. Pixel values are in
 *   BT.2020 ST2084 (PQ) encoding.
 */
typedef enum EGPUSwapchainComposition {
	SWAPCHAINCOMPOSITION_SDR,
	SWAPCHAINCOMPOSITION_SDR_LINEAR,
	SWAPCHAINCOMPOSITION_HDR_EXTENDED_LINEAR,
	SWAPCHAINCOMPOSITION_HDR10_ST2084
} EGPUSwapchainComposition;

typedef enum EImageFormat {
	BMP,
	PNG,
} EImageFormat;

typedef enum GPUTextureFormat
{
    TEXTUREFORMAT_INVALID,

    /* Unsigned Normalized Float Color Formats */
    TEXTUREFORMAT_A8_UNORM,
    TEXTUREFORMAT_R8_UNORM,
    TEXTUREFORMAT_R8G8_UNORM,
    TEXTUREFORMAT_R8G8B8A8_UNORM,
    TEXTUREFORMAT_R16_UNORM,
    TEXTUREFORMAT_R16G16_UNORM,
    TEXTUREFORMAT_R16G16B16A16_UNORM,
    TEXTUREFORMAT_R10G10B10A2_UNORM,
    TEXTUREFORMAT_B5G6R5_UNORM,
    TEXTUREFORMAT_B5G5R5A1_UNORM,
    TEXTUREFORMAT_B4G4R4A4_UNORM,
    TEXTUREFORMAT_B8G8R8A8_UNORM,
    /* Compressed Unsigned Normalized Float Color Formats */
    TEXTUREFORMAT_BC1_RGBA_UNORM,
    TEXTUREFORMAT_BC2_RGBA_UNORM,
    TEXTUREFORMAT_BC3_RGBA_UNORM,
    TEXTUREFORMAT_BC4_R_UNORM,
    TEXTUREFORMAT_BC5_RG_UNORM,
    TEXTUREFORMAT_BC7_RGBA_UNORM,
    /* Compressed Signed Float Color Formats */
    TEXTUREFORMAT_BC6H_RGB_FLOAT,
    /* Compressed Unsigned Float Color Formats */
    TEXTUREFORMAT_BC6H_RGB_UFLOAT,
    /* Signed Normalized Float Color Formats  */
    TEXTUREFORMAT_R8_SNORM,
    TEXTUREFORMAT_R8G8_SNORM,
    TEXTUREFORMAT_R8G8B8A8_SNORM,
    TEXTUREFORMAT_R16_SNORM,
    TEXTUREFORMAT_R16G16_SNORM,
    TEXTUREFORMAT_R16G16B16A16_SNORM,
    /* Signed Float Color Formats */
    TEXTUREFORMAT_R16_FLOAT,
    TEXTUREFORMAT_R16G16_FLOAT,
    TEXTUREFORMAT_R16G16B16A16_FLOAT,
    TEXTUREFORMAT_R32_FLOAT,
    TEXTUREFORMAT_R32G32_FLOAT,
    TEXTUREFORMAT_R32G32B32A32_FLOAT,
    /* Unsigned Float Color Formats */
    TEXTUREFORMAT_R11G11B10_UFLOAT,
    /* Unsigned Integer Color Formats */
    TEXTUREFORMAT_R8_UINT,
    TEXTUREFORMAT_R8G8_UINT,
    TEXTUREFORMAT_R8G8B8A8_UINT,
    TEXTUREFORMAT_R16_UINT,
    TEXTUREFORMAT_R16G16_UINT,
    TEXTUREFORMAT_R16G16B16A16_UINT,
    TEXTUREFORMAT_R32_UINT,
    TEXTUREFORMAT_R32G32_UINT,
    TEXTUREFORMAT_R32G32B32A32_UINT,
    /* Signed Integer Color Formats */
    TEXTUREFORMAT_R8_INT,
    TEXTUREFORMAT_R8G8_INT,
    TEXTUREFORMAT_R8G8B8A8_INT,
    TEXTUREFORMAT_R16_INT,
    TEXTUREFORMAT_R16G16_INT,
    TEXTUREFORMAT_R16G16B16A16_INT,
    TEXTUREFORMAT_R32_INT,
    TEXTUREFORMAT_R32G32_INT,
    TEXTUREFORMAT_R32G32B32A32_INT,
    /* SRGB Unsigned Normalized Color Formats */
    TEXTUREFORMAT_R8G8B8A8_UNORM_SRGB,
    TEXTUREFORMAT_B8G8R8A8_UNORM_SRGB,
    /* Compressed SRGB Unsigned Normalized Color Formats */
    TEXTUREFORMAT_BC1_RGBA_UNORM_SRGB,
    TEXTUREFORMAT_BC2_RGBA_UNORM_SRGB,
    TEXTUREFORMAT_BC3_RGBA_UNORM_SRGB,
    TEXTUREFORMAT_BC7_RGBA_UNORM_SRGB,
    /* Depth Formats */
    TEXTUREFORMAT_D16_UNORM,
    TEXTUREFORMAT_D24_UNORM,
    TEXTUREFORMAT_D32_FLOAT,
    TEXTUREFORMAT_D24_UNORM_S8_UINT,
    TEXTUREFORMAT_D32_FLOAT_S8_UINT,
    /* Compressed ASTC Normalized Float Color Formats*/
    TEXTUREFORMAT_ASTC_4x4_UNORM,
    TEXTUREFORMAT_ASTC_5x4_UNORM,
    TEXTUREFORMAT_ASTC_5x5_UNORM,
    TEXTUREFORMAT_ASTC_6x5_UNORM,
    TEXTUREFORMAT_ASTC_6x6_UNORM,
    TEXTUREFORMAT_ASTC_8x5_UNORM,
    TEXTUREFORMAT_ASTC_8x6_UNORM,
    TEXTUREFORMAT_ASTC_8x8_UNORM,
    TEXTUREFORMAT_ASTC_10x5_UNORM,
    TEXTUREFORMAT_ASTC_10x6_UNORM,
    TEXTUREFORMAT_ASTC_10x8_UNORM,
    TEXTUREFORMAT_ASTC_10x10_UNORM,
    TEXTUREFORMAT_ASTC_12x10_UNORM,
    TEXTUREFORMAT_ASTC_12x12_UNORM,
    /* Compressed SRGB ASTC Normalized Float Color Formats*/
    TEXTUREFORMAT_ASTC_4x4_UNORM_SRGB,
    TEXTUREFORMAT_ASTC_5x4_UNORM_SRGB,
    TEXTUREFORMAT_ASTC_5x5_UNORM_SRGB,
    TEXTUREFORMAT_ASTC_6x5_UNORM_SRGB,
    TEXTUREFORMAT_ASTC_6x6_UNORM_SRGB,
    TEXTUREFORMAT_ASTC_8x5_UNORM_SRGB,
    TEXTUREFORMAT_ASTC_8x6_UNORM_SRGB,
    TEXTUREFORMAT_ASTC_8x8_UNORM_SRGB,
    TEXTUREFORMAT_ASTC_10x5_UNORM_SRGB,
    TEXTUREFORMAT_ASTC_10x6_UNORM_SRGB,
    TEXTUREFORMAT_ASTC_10x8_UNORM_SRGB,
    TEXTUREFORMAT_ASTC_10x10_UNORM_SRGB,
    TEXTUREFORMAT_ASTC_12x10_UNORM_SRGB,
    TEXTUREFORMAT_ASTC_12x12_UNORM_SRGB,
    /* Compressed ASTC Signed Float Color Formats*/
    TEXTUREFORMAT_ASTC_4x4_FLOAT,
    TEXTUREFORMAT_ASTC_5x4_FLOAT,
    TEXTUREFORMAT_ASTC_5x5_FLOAT,
    TEXTUREFORMAT_ASTC_6x5_FLOAT,
    TEXTUREFORMAT_ASTC_6x6_FLOAT,
    TEXTUREFORMAT_ASTC_8x5_FLOAT,
    TEXTUREFORMAT_ASTC_8x6_FLOAT,
    TEXTUREFORMAT_ASTC_8x8_FLOAT,
    TEXTUREFORMAT_ASTC_10x5_FLOAT,
    TEXTUREFORMAT_ASTC_10x6_FLOAT,
    TEXTUREFORMAT_ASTC_10x8_FLOAT,
    TEXTUREFORMAT_ASTC_10x10_FLOAT,
    TEXTUREFORMAT_ASTC_12x10_FLOAT,
    TEXTUREFORMAT_ASTC_12x12_FLOAT
} EGPUTextureFormat;

typedef struct {
	Texture* texture;
	Sampler* sampler;
	GPUTransferBuffer* transform_transfer_data_buffer;
	GPUBuffer* transform_ro_buffer;
} GPULayerData;

DARRAY_TYPE_NAMED(GPULayerData, gpu_layer_data);

#ifdef __cplusplus
}
#endif
