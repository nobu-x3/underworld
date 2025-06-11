#pragma once
#include <SDL3/SDL_gpu.h>

// For now we're just using SDL but making the user use our names makes it easier to switch to alternative in the future

typedef SDL_GPUCommandBuffer GPUCommandBuffer;
typedef SDL_GPUDevice RenderDevice;
typedef SDL_GPUTexture Texture;
typedef SDL_Window Window;
typedef SDL_GPUShader Shader;
typedef SDL_GPUGraphicsPipelineCreateInfo GraphicsPipelineCreateInfo;
typedef SDL_GPUGraphicsPipeline GraphicsPipeline;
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

typedef struct Color {
	float r;
	float g;
	float b;
	float a;
} Color;

typedef enum EShaderStage
{
    SHADERSTAGE_VERTEX,
    SHADERSTAGE_FRAGMENT
} EShaderStage;
