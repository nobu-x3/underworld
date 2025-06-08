project(sapfire_core)
set(CMAKE_BINARY_DIR "${UNDERWORLD_BINARY_DIR}")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${UNDERWORLD_RUNTIME_OUTPUT_DIRECTORY}")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${UNDERWORLD_LIBRARY_OUTPUT_DIRECTORY}")

set(CMAKE_EXPORT_COMPILE_COMMANDS True)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_compile_definitions(PRIVATE CORE_EXPORT) #define CORE_EXPORT
if($<CONFIGURATION> MATCHES "Debug")
    add_compile_definitions(_DEBUG) #define _DEBUG    
endif()

set(LIB_NAME ${PROJECT_NAME})

set(CORELIB_FILES
    src/sfstrings.cpp
    src/logger.cpp
    src/threads/mutex.cpp
    src/memory/dynamic_allocator.cpp
    src/memory/sfmemory.cpp
    src/containers/freelist.cpp
    src/platform/platform_linux.cpp
)
add_library(${LIB_NAME} 
    ${CORELIB_FILES}
)
target_include_directories(${LIB_NAME} PUBLIC "include")
target_compile_options(${LIB_NAME} PRIVATE -Wno-pointer-arith)

if(BUILD_TESTS)
    project(coretests VERSION 0.1 LANGUAGES CXX)
    include(FetchContent)
    FetchContent_Declare(
        googletest
        # Specify the commit you depend on and update it regularly.
        URL https://github.com/google/googletest/archive/5376968f6948923e2411081fd9372e71a59d8e77.zip
    )
    # For Windows: Prevent overriding the parent project's compiler/linker settings
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)
    set(CORETESTS
        tests/dynalloc_tests.cpp
    )
    enable_testing()
    add_executable(coretests
        ${CORELIB_FILES}
        ${CORETESTS}
    )
    target_link_libraries(coretests PRIVATE GTest::gtest_main)
    target_include_directories(coretests PUBLIC include)
    include(GoogleTest)
    gtest_discover_tests(coretests)
endif()