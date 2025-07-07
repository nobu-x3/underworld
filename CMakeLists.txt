cmake_minimum_required(VERSION 3.25)

project(underworld)
set(CMAKE_BINARY_DIR "${CMAKE_CURRENT_SOURCE_DIR}/bin")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/$<CONFIGURATION>")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/$<CONFIGURATION>")
set(CMAKE_INSTALL_PREFIX "${CMAKE_BINARY_DIR}" CACHE INTERNAL "")
set(CMAKE_EXPORT_COMPILE_COMMANDS True)
set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

set(UNDERWORLD_CMAKE_SOURCE_DIR ${CMAKE_CURRENT_SOURCE_DIR})
set(UNDERWORLD_BINARY_DIR "${CMAKE_CURRENT_SOURCE_DIR}/bin")
set(UNDERWORLD_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/$<CONFIGURATION>")
set(UNDERWORLD_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/$<CONFIGURATION>")
set(UNDERWORLD_INSTALL_PREFIX "${CMAKE_BINARY_DIR}" CACHE INTERNAL "")

# if ((APPLE AND NOT CMAKE_SYSTEM_NAME MATCHES "Darwin") OR EMSCRIPTEN)
# set(BUILD_SHARED_LIBS OFF CACHE INTERNAL "")    # Disable shared builds on platforms where it does not make sense to use them
# set(SDL_SHARED OFF)
# else()
# set(SDL_SHARED ON)
# endif()
if(MSVC)
    if(NOT CMAKE_GENERATOR STREQUAL "Ninja")
        add_definitions(/MP) # parallelize each target, unless Ninja is the generator
    endif()
endif()

set(EXECUTABLE_NAME ${PROJECT_NAME})

# Create an executable or a shared library based on the platform and add our sources to it
if(ANDROID)
    # The SDL java code is hardcoded to load libmain.so on android, so we need to change EXECUTABLE_NAME
    set(EXECUTABLE_NAME main)
    add_library(${EXECUTABLE_NAME} SHARED)
else()
    add_executable(${EXECUTABLE_NAME})
endif()

# What is iosLaunchScreen.storyboard? This file describes what Apple's mobile platforms
# should show the user while the application is starting up. If you don't include one,
# then you get placed in a compatibility mode that does not allow HighDPI.
# This file is referenced inside Info.plist.in, where it is marked as the launch screen file.
# It is also ignored on non-Apple platforms.

# Add your sources to the target
target_sources(${EXECUTABLE_NAME}
    PRIVATE
    src/main.c
    src/app.c

    # src/iosLaunchScreen.storyboard
)

# if(APPLE)
# target_sources("${EXECUTABLE_NAME}" PRIVATE "src/logo.png")
# endif()

# we use EXCLUDE_FROM_ALL so that its install targets and configs don't
# pollute upwards into our configuration.
execute_process(COMMAND git submodule update --init -- "${SDL_LIB_PATH}"
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
set(SDL_STATIC OFF CACHE BOOL "" FORCE)
set(SDL_SHARED ON CACHE BOOL "" FORCE)

# TTF
set(SDLTTF_VENDORED ON)

# mixer
set(SDLMIXER_MIDI_NATIVE OFF) # disable formats we don't use to make the build faster and smaller. Also some of these don't work on all platforms so you'll need to do some experimentation.
set(SDLMIXER_GME OFF)
set(SDLMIXER_WAVPACK OFF)
set(SDLMIXER_MOD OFF)
set(SDLMIXER_OPUS OFF)
set(SDLMIXER_VENDORED ON)

# image
set(SDLIMAGE_VENDORED ON)
set(SDLIMAGE_AVIF OFF) # disable formats we don't use to make the build faster and smaller.
set(SDLIMAGE_BMP ON)
set(SDLIMAGE_JPEG OFF)
set(SDLIMAGE_WEBP OFF)

add_subdirectory(vendor/SDL EXCLUDE_FROM_ALL)
add_subdirectory(vendor/SDL_image EXCLUDE_FROM_ALL)

get_filename_component(SDL_INCL_PATH "vendor/SDL/include" ABSOLUTE)
get_filename_component(SDL_LIB_PATH "vendor/SDL" ABSOLUTE)
get_filename_component(SDL_IMAGE_LIB_PATH "vendor/SDL_image" ABSOLUTE)
get_filename_component(CORE_PATH "core" ABSOLUTE)
get_filename_component(RENDERLIB_PATH "renderlib" ABSOLUTE)
get_filename_component(GAMELIB_PATH "gamelib" ABSOLUTE)

set(SDL_LIB_NAME SDL3::SDL3)
set(SDL_IMAGE_LIB_NAME SDL3_image::SDL3_image)

add_subdirectory(${CORE_PATH} EXCLUDE_FROM_ALL)

add_subdirectory(renderlib EXCLUDE_FROM_ALL)

add_subdirectory(gamelib EXCLUDE_FROM_ALL)

# on Visual Studio, set our app as the default project
set_property(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT "${EXECUTABLE_NAME}")

target_include_directories(${EXECUTABLE_NAME} PUBLIC "include" "${CORE_PATH}/include" "${RENDERLIB_PATH}/include" "${GAMELIB_PATH}/include")

target_link_libraries(${EXECUTABLE_NAME} PUBLIC

    # SDL3_ttf::SDL3_ttf      # remove if you are not using SDL_ttf
    # SDL3_mixer::SDL3_mixer  # remove if you are not using SDL_mixer
    ${SDL_IMAGE_LIB_NAME} # remove if you are not using SDL_image
    SDL3::SDL3 # If using satelite libraries, SDL must be the last item in the list.
    sapfire_core
    renderlib
    gamelib
)

if(BUILD_EDITOR)
    add_subdirectory(editor EXCLUDE_FROM_ALL)
endif(BUILD_EDITOR)
