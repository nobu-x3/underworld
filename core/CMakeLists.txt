add_library(core)

target_sources(core
    PUBLIC
    FILE_SET cxx_modules TYPE CXX_MODULES FILES
    core.ixx
    types.ixx
    utils.ixx
    input.ixx
    memory/memory.ixx
    memory/allocators.ixx
    stl/list.ixx
    stl/string.ixx
    stl/vector.ixx
    stl/unordered_map.ixx
    stl/result.ixx
    PRIVATE
    src/input.cpp
    src/memory/memory.cpp
    src/memory/linear_allocator.cpp
    src/memory/fixed_block_pool.cpp
)

target_link_libraries(core PUBLIC SDL3::SDL3)

target_compile_features(core PUBLIC cxx_std_23)
