project(renderlib)

set(CMAKE_BINARY_DIR "${UNDERWORLD_BINARY_DIR}")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${UNDERWORLD_RUNTIME_OUTPUT_DIRECTORY}")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${UNDERWORLD_LIBRARY_OUTPUT_DIRECTORY}")

set(CMAKE_EXPORT_COMPILE_COMMANDS True)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_compile_definitions(PRIVATE RENDERLIB_EXPORT) #define RENDERLIB_EXPORT
if($<CONFIGURATION> MATCHES "Debug")
    add_compile_definitions(_DEBUG) #define _DEBUG    
endif()

set(LIB_NAME ${PROJECT_NAME})

set(RENDERLIB_FILES
    src/renderapi.cpp
    src/resources.cpp
)

add_library(${LIB_NAME} 
    ${RENDERLIB_FILES}
)

target_include_directories(${LIB_NAME} PUBLIC "include" PRIVATE ${SDL_INCL_PATH})
target_compile_options(${LIB_NAME} PRIVATE -Wno-pointer-arith)
target_link_libraries(${LIB_NAME} PUBLIC ${SDL_LIB_NAME} PRIVATE sapfire_core SDL3_shadercross::SDL3_shadercross)