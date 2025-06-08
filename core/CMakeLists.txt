project(sapfire_core)
set(CMAKE_BINARY_DIR "${CMAKE_CURRENT_SOURCE_DIR}/bin")
set(CMAKE_EXPORT_COMPILE_COMMANDS True)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_compile_definitions(PRIVATE CORE_EXPORT) #define CORE_EXPORT
if($<CONFIGURATION> MATCHES "Debug")
    add_compile_definitions(_DEBUG) #define _DEBUG    
endif()

set(LIB_NAME ${PROJECT_NAME})

add_library(${LIB_NAME} 
    src/strings.cpp
    src/logger.cpp
    src/threads/mutex.cpp
    src/memory/dynamic_allocator.cpp
    src/memory/sfmemory.cpp
    src/containers/freelist.cpp
    src/platform/platform_linux.cpp
)
target_include_directories(${LIB_NAME} PUBLIC "include")
target_compile_options(${LIB_NAME} PRIVATE -Wno-pointer-arith)