project(sapfire_core)
set(CMAKE_BINARY_DIR "${UNDERWORLD_BINARY_DIR}")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${UNDERWORLD_RUNTIME_OUTPUT_DIRECTORY}")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${UNDERWORLD_LIBRARY_OUTPUT_DIRECTORY}")

set(CMAKE_EXPORT_COMPILE_COMMANDS True)
set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

add_compile_definitions(PRIVATE CORE_EXPORT) #define CORE_EXPORT
if($<CONFIGURATION> MATCHES "Debug")
    add_compile_definitions(_DEBUG) #define _DEBUG
endif()

set(LIB_NAME ${PROJECT_NAME})

set(CORELIB_FILES
    src/sfstrings.c
    src/logger.c
    src/threads/mutex.c
    src/memory/dynamic_allocator.c
    src/memory/sfmemory.c
    src/containers/freelist.c
    src/containers/darray.c
    src/containers/hashmap.c
    src/platform/platform_linux.c
    src/types/rect.c
    src/types/matrix.c
)
add_library(${LIB_NAME}
    ${CORELIB_FILES}
)
target_include_directories(${LIB_NAME} PUBLIC "include")

# Check for Clang/AppleClang
message(STATUS "CMake compiler: ${CMAKE_C_COMPILER_ID}\n")
if(CMAKE_C_COMPILER_ID MATCHES "Clang")
    # Add -fblocks compiler flag for Clang
    target_compile_options(${LIB_NAME} PUBLIC -fblocks)

    # Handle BlocksRuntime linking (non-Apple only)
    if(NOT APPLE)
        # Try to find system library first
        find_library(BLOCKS_RUNTIME_LIB BlocksRuntime)
        find_path(BLOCKS_RUNTIME_INCLUDE_DIR Block.h)

        if(BLOCKS_RUNTIME_LIB AND BLOCKS_RUNTIME_INCLUDE_DIR)
            message(STATUS "Found system BlocksRuntime: ${BLOCKS_RUNTIME_LIB}")
            if(UNIX)
                target_link_libraries(${LIB_NAME} PUBLIC m ${BLOCKS_RUNTIME_LIB})
            else()
                target_link_libraries(${LIB_NAME} PUBLIC ${BLOCKS_RUNTIME_LIB})
            endif()
        else()
            # Fetch and build BlocksRuntime from source
            message(STATUS "BlocksRuntime not found - building from source")

            include(FetchContent)
            FetchContent_Declare(
                blocksruntime
                GIT_REPOSITORY https://github.com/mackyle/blocksruntime.git
                GIT_TAG        master
            )
            FetchContent_MakeAvailable(blocksruntime)

            # Determine library path based on platform
            if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
                set(BLOCKS_RUNTIME_LIB_PATH "${blocksruntime_SOURCE_DIR}/libBlocksRuntime.so")
            elseif(CMAKE_SYSTEM_NAME STREQUAL "Darwin")
                set(BLOCKS_RUNTIME_LIB_PATH "${blocksruntime_SOURCE_DIR}/libBlocksRuntime.dylib")
            else()
                set(BLOCKS_RUNTIME_LIB_PATH "${blocksruntime_SOURCE_DIR}/libBlocksRuntime.a")
            endif()

            # Add custom build command
            add_custom_command(
                OUTPUT "${BLOCKS_RUNTIME_LIB_PATH}"
                COMMAND rm -f "${BLOCKS_RUNTIME_LIB_PATH}"  # Clean first
                COMMAND ${blocksruntime_SOURCE_DIR}/buildlib -shared
                WORKING_DIRECTORY ${blocksruntime_SOURCE_DIR}
                COMMENT "Building BlocksRuntime from source"
            )
            # Add custom target
            add_custom_target(BlocksRuntime_Target
                DEPENDS "${BLOCKS_RUNTIME_LIB_PATH}"
            )

            # Link against the built library
            if(UNIX)
                target_link_libraries(${LIB_NAME} PUBLIC "${BLOCKS_RUNTIME_LIB_PATH}" PRIVATE m)
            else()
                target_link_libraries(${LIB_NAME} PUBLIC "${BLOCKS_RUNTIME_LIB_PATH}")
            endif()

            target_include_directories(${LIB_NAME} PUBLIC "${blocksruntime_SOURCE_DIR}")
            add_dependencies(${LIB_NAME} BlocksRuntime_Target)
        endif()
    endif()
else()
    if(UNIX AND NOT APPLE)
        target_link_libraries(${LIB_NAME} PUBLIC m)
    endif()
endif()

set_target_properties(${LIB_NAME} PROPERTIES LINKER_LANGUAGE C)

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
        tests/dynalloc_tests.c
    )
    enable_testing()
    add_executable(coretests
        ${CORELIB_FILES}
        ${CORETESTS}
    )
    target_link_libraries(coretests PUBLIC m PRIVATE GTest::gtest_main)
    target_include_directories(coretests PUBLIC include)
    include(GoogleTest)
    gtest_discover_tests(coretests)
endif()
