#pragma once
#include <SDL3/SDL_gpu.h>

// For now we're just using SDL but making the user use our names makes it easier to switch to alternative in the future

using GPUCommandBuffer = SDL_GPUCommandBuffer;
using RenderDevice = SDL_GPUDevice;
using Texture = SDL_GPUTexture;
using Window = SDL_Window;
using Shader = SDL_GPUShader;
using EShaderStage = SDL_GPUShaderStage;
using GraphicsPipelineCreateInfo = SDL_GPUGraphicsPipelineCreateInfo;
using GraphicsPipeline = SDL_GPUGraphicsPipeline;
using PrimitiveType = SDL_GPUPrimitiveType;
using RasterizerState = SDL_GPURasterizerState;
using MultisampleState = SDL_GPUMultisampleState;
using DepthStencileState = SDL_GPUDepthStencilState;
using GraphicsPipelineTargetInfo = SDL_GPUGraphicsPipelineTargetInfo;
using ColorTargetDescription = SDL_GPUColorTargetDescription;
using ColorTargetInfo = SDL_GPUColorTargetInfo;
using RenderPass = SDL_GPURenderPass;
using DepthStencilTargetInfo = SDL_GPUDepthStencilTargetInfo;
using Viewport = SDL_GPUViewport;
using Rect = SDL_Rect;

typedef struct Color {
	float r;
	float g;
	float b;
	float a;
} Color;
