project(sapfire_core)
set(CMAKE_BINARY_DIR "${CMAKE_CURRENT_SOURCE_DIR}/bin")
set(CMAKE_EXPORT_COMPILE_COMMANDS True)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_compile_definitions(CORE_EXPORT) #define CORE_EXPORT
if($<CONFIGURATION> matches "Debug")
    add_compile_definitions(_DEBUG) #define _DEBUG    
endif

set(LIB_NAME ${PROJECT_NAME})

add_library(${LIB_NAME} 
    src/memory/sfmemory.cpp
)
target_include_directories(${LIB_NAME} PUBLIC "include")