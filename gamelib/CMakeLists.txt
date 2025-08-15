project(gamelib)

set(CMAKE_BINARY_DIR "${UNDERWORLD_BINARY_DIR}")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${UNDERWORLD_RUNTIME_OUTPUT_DIRECTORY}")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${UNDERWORLD_LIBRARY_OUTPUT_DIRECTORY}")

set(CMAKE_EXPORT_COMPILE_COMMANDS True)
set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

add_compile_definitions(PRIVATE GAMELIB_EXPORT) #define RENDERLIB_EXPORT
if($<CONFIGURATION> MATCHES "Debug")
    add_compile_definitions(_DEBUG) #define _DEBUG
endif()

set(LIB_NAME ${PROJECT_NAME})

set(GAMELIB_FILES
    src/scene/scene_data.c
    src/entities/entity.c
    src/entities/components/transform2d.c
    src/entities/components/spritebook.c
    src/resources/atlas.c
)

add_library(${LIB_NAME}
    ${GAMELIB_FILES}
)

target_include_directories(${LIB_NAME} PUBLIC "include" PRIVATE ${SDL_INCL_PATH} "${SDL_IMAGE_LIB_PATH}/include")
target_compile_options(${LIB_NAME} PRIVATE -Wno-pointer-arith)
target_link_libraries(${LIB_NAME} PUBLIC ${SDL_LIB_NAME} ${SDL_IMAGE_LIB_NAME} sapfire_core renderlib)

set_target_properties(${LIB_NAME} PROPERTIES LINKER_LANGUAGE C)
