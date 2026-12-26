################################################################################
# Custom cmake module for CEGUI to find SDL3
#
# Set the SDL3DIR environment variable or CMAKE_PREFIX_PATH to the SDL3 folder
# if it is not in a default location. SDL3_main is header only and does not need
# a library.
################################################################################
include(FindPackageHandleStandardArgs)

if (CMAKE_SIZEOF_VOID_P EQUAL 8)
    set (_SDL3_VC_LIB lib/x64)
else()
    set (_SDL3_VC_LIB lib/x86)
endif()

find_path(SDL3_H_PATH NAMES SDL3/SDL.h HINTS ENV SDL3DIR PATH_SUFFIXES include)
find_library(SDL3_LIB NAMES SDL3 HINTS ENV SDL3DIR PATH_SUFFIXES ${_SDL3_VC_LIB} lib64 lib)
mark_as_advanced(SDL3_H_PATH SDL3_LIB)
unset (_SDL3_VC_LIB)

unset (SDL3_VERSION)
if (SDL3_H_PATH AND EXISTS "${SDL3_H_PATH}/SDL3/SDL_version.h")
    foreach (_PART MAJOR MINOR MICRO)
        file (STRINGS "${SDL3_H_PATH}/SDL3/SDL_version.h" _LINE REGEX "^#define SDL_${_PART}_VERSION +[0-9]+")
        string (REGEX REPLACE "^.*_VERSION +([0-9]+).*$" "\\1" _SDL3_${_PART} "${_LINE}")
    endforeach()
    set (SDL3_VERSION "${_SDL3_MAJOR}.${_SDL3_MINOR}.${_SDL3_MICRO}")
endif()

find_package_handle_standard_args(SDL3 REQUIRED_VARS SDL3_LIB SDL3_H_PATH VERSION_VAR SDL3_VERSION)

# set up output vars
if (SDL3_FOUND)
    set (SDL3_INCLUDE_DIR ${SDL3_H_PATH})
    set (SDL3_LIBRARIES ${SDL3_LIB})
else()
    set (SDL3_INCLUDE_DIR)
    set (SDL3_LIBRARIES)
endif()
