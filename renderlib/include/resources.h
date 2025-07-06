#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include "defines.h"
#include "render_platform.h"

#define SHADERFORMAT_SPIRV (1u << 1)
#define SHADERFORMAT_DXBC (1u << 2)
#define SHADERFORMAT_DXIL (1u << 3)
#define SHADERFORMAT_MSL (1u << 4)
#define SHADERFORMAT_METALLIB (1u << 5)

/*
 * @brief Creates a shader to be used when creating a graphics pipeline.
 * Shader resource bindings must be authored to follow a particular order depending on the shader format.
 * For SPIR-V shaders, use the following resource sets:
 * For vertex shaders:
 * \- 0: Sampled textures, followed by storage textures, followed by storage buffers
 * \- 1: Uniform buffers
 * For fragment shaders:
 * \- 2: Sampled textures, followed by storage textures, followed by storage buffers
 * \- 3: Uniform buffers
 * For DXBC and DXIL shaders, use the following register order:
 * For vertex shaders:
 * \- (t[n], space0): Sampled textures, followed by storage textures, followed by storage buffers
 * \- (s[n], space0): Samplers with indices corresponding to the sampled textures
 * \- (b[n], space1): Uniform buffers
 * For pixel shaders:
 * \- (t[n], space2): Sampled textures, followed by storage textures, followed by storage buffers
 * \- (s[n], space2): Samplers with indices corresponding to the sampled textures
 * \- (b[n], space3): Uniform buffers
 * For MSL/metallib, use the following order:
 * \- [[texture]\]: Sampled textures, followed by storage textures
 * \- [[sampler]\]: Samplers with indices corresponding to the sampled textures
 * \- [[buffer]\]: Uniform buffers, followed by storage buffers. Vertex buffer 0 is bound at [[buffer(14)]], vertex buffer 1 at [[buffer(15)]], and so on.
 * Rather than manually authoring vertex buffer indices, use the [[stage_in]] attribute which will automatically use the vertex input information from the SDL_GPUGraphicsPipeline.
 * Shader semantics other than system-value semantics do not matter in D3D12 and for ease of use the SDL implementation assumes that non system-value semantics will all be
 * TEXCOORD. If you are using HLSL as the shader source language, your vertex semantics should start at TEXCOORD0 and increment like so: TEXCOORD1, TEXCOORD2, etc
 * @param The graphics device used to create the shader.
 * @param full path (or at least relative if you're working in the same directory as the executable that uses this function) to the shader file.
 * @param Shader stage.
 * @param Format of the shader (SPIRV, DXBC, DXIL, MSL, metallib).
 * @param Number of samplers used by the shader.
 * @param Number of uniform buffers used by the shader.
 * @param Number of storage buffers used by the shader.
 * @param Number of storage textures used by the shader.
 * */
RENDERAPI Shader *renderapi_load_shader(RenderDevice *device, const char *shader_path, const EShaderStage stage, const u32 shader_format, const u32 sampler_count,
										const u32 uniform_buffer_count, const u32 storage_buffer_count, const u32 storage_texture_count);

/*
 * @brief Frees the given shader as soon as it is safe to do so.
 * You must not reference the shader after calling this function.
 * @param A GPU context.
 * @param A shader to be destroyed.
 * */
RENDERAPI void renderapi_release_shader(RenderDevice *dvc, Shader *shader);

/*
 * @brief Loads an Image from give path and converts it to the given format if needed.
 * @param path Path to the image.
 * @param channels Number of channels (should be 4 in most cases)
 * */
RENDERAPI Image *renderapi_load_image_from_path(const char *path, u32 channels);

/*
 * @brief Loads an Image given buffer and converts it to the given format if needed.
 * @param buffer Buffer containing an image.
 * @param size Size of the buffer.
 * @param channels Number of channels (should be 4 in most cases)
 * */
RENDERAPI Image *renderapi_load_image_from_buffer(char *buffer, u32 size, u32 channels);

/*
 * @brief Free an image. It is safe to pass NULL to this function.
 * @param img the Image to free.
 * @threadsafety No other thread should be using the image when it is freed.
 * */
RENDERAPI void renderapi_free_image(Image *img);

#ifdef __cplusplus
}
#endif
