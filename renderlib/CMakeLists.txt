project(renderlib)

set(CMAKE_BINARY_DIR "${UNDERWORLD_BINARY_DIR}")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${UNDERWORLD_RUNTIME_OUTPUT_DIRECTORY}")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${UNDERWORLD_LIBRARY_OUTPUT_DIRECTORY}")

set(CMAKE_EXPORT_COMPILE_COMMANDS True)
set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

add_compile_definitions(PRIVATE RENDERLIB_EXPORT) #define RENDERLIB_EXPORT
if($<CONFIGURATION> MATCHES "Debug")
    add_compile_definitions(_DEBUG) #define _DEBUG
endif()

set(LIB_NAME ${PROJECT_NAME})

set(RENDERLIB_FILES
    src/renderapi.c
    src/resources.c
)

add_library(${LIB_NAME}
    ${RENDERLIB_FILES}
)

# set(DirectXShaderCompiler_INCLUDE_PATH ${VULKAN_SDK}/include/dxc)
# set(DirectXShaderCompiler_dxcompiler_LIBRARY ${VULKAN_SDK}/lib/libdxcompiler.so)
# set(DirectXShaderCompiler_dxil_LIBRARY ${VULKAN_SDK}/lib/libLLVMDXIL.a)


# include(FetchContent)
# FetchContent_Declare(
#     SDL_shadercross
#     GIT_REPOSITORY https://github.com/libsdl-org/SDL_shadercross.git
#     GIT_TAG main
# )
# set(SDLSHADERCROSS_STATIC Off)
# set(SDLSHADERCROSS_SHARED On)
# set(SDLSHADERCROSS_CLI Off)
# set(SDLSHADERCROSS_INSTALL Off)
# FetchContent_MakeAvailable(SDL_shadercross)

target_include_directories(${LIB_NAME} PUBLIC "include" PRIVATE ${SDL_INCL_PATH} "${SDL_IMAGE_LIB_PATH}/include")
target_compile_options(${LIB_NAME} PRIVATE -Wno-pointer-arith)
target_link_libraries(${LIB_NAME} PUBLIC ${SDL_LIB_NAME} ${SDL_IMAGE_LIB_NAME} sapfire_core)

set_target_properties(${LIB_NAME} PROPERTIES LINKER_LANGUAGE C)
