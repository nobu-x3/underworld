add_library(core)

target_sources(core
    PUBLIC
    FILE_SET cxx_modules TYPE CXX_MODULES FILES
    core.ixx
    types.ixx
    utils.ixx
    memory/memory.ixx
    memory/allocators.ixx
    stl.ixx
    PRIVATE
    src/memory/memory.cpp
    src/memory/linear_allocator.cpp
    src/memory/fixed_block_pool.cpp
)

target_compile_features(core PUBLIC cxx_std_23)
