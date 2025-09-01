cmake_minimum_required(VERSION 3.28)
# set(CMAKE_CXX_SCAN_FOR_MODULES OFF CACHE BOOL "Disable C++ module import scanning" FORCE)

project(underworld LANGUAGES CXX)

option(BUILD_EDITOR "Turn this on to build editor only, builds game if off" Off)
set(CMAKE_BINARY_DIR "${CMAKE_CURRENT_SOURCE_DIR}/bin")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/$<CONFIGURATION>")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/$<CONFIGURATION>")
set(CMAKE_INSTALL_PREFIX "${CMAKE_BINARY_DIR}" CACHE INTERNAL "")
set(CMAKE_EXPORT_COMPILE_COMMANDS True)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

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

set(SDL_LIB_NAME SDL3::SDL3)
set(SDL_IMAGE_LIB_NAME SDL3_image::SDL3_image)


if(BUILD_EDITOR)
    add_subdirectory(editor)
else()
    add_subdirectory(core)
    add_subdirectory(game)
endif()
