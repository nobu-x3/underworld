add_library(core)

target_sources(core
    PUBLIC
    FILE_SET cxx_modules TYPE CXX_MODULES FILES
    core.ixx
    types.ixx
    utils.ixx
    input.ixx
    logger.ixx
    memory/memory.ixx
    memory/allocators.ixx
    platform/platform.ixx
    platform/window.ixx
    platform/events.ixx
    platform/filesystem.ixx
    rendering/render_context.ixx
    rendering/shader.ixx
    rendering/texture.ixx
    rendering/gpu_buffers.ixx
    stl/list.ixx
    stl/string.ixx
    stl/vector.ixx
    stl/unordered_map.ixx
    stl/result.ixx
    stl/functional.ixx
    stl/datastream.ixx
    gameplay/scene.ixx
    PRIVATE
    src/memory/memory.cpp
    src/memory/linear_allocator.cpp
    src/memory/fixed_block_pool.cpp
    src/gameplay/scene.cpp
    src/input.cpp
    src/logger.cpp
    src/platform/platform.cpp
    src/platform/window.cpp
    src/platform/filesystem.cpp
    src/rendering/render_context.cpp
    src/rendering/shader.cpp
    src/rendering/texture.cpp
    src/rendering/gpu_buffers.cpp
)

target_link_libraries(core PUBLIC ${SDL_LIB_NAME} ${SDL_IMAGE_LIB_NAME})

target_compile_features(core PUBLIC cxx_std_23)
