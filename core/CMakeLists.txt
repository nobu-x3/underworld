add_library(core)

target_sources(core
    PUBLIC
    FILE_SET cxx_modules TYPE CXX_MODULES FILES
    core.ixx
    types.ixx
    memory.ixx
    allocators.ixx
    utils.ixx
    stl.ixx
    PRIVATE
    src/memory.cpp
    src/linear_allocator.cpp
    src/fixed_block_pool.cpp
)

target_compile_features(core PUBLIC cxx_std_23)
