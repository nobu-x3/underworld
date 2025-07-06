#pragma once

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

#ifdef __cplusplus
}
#endif
