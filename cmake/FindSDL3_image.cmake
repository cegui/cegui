################################################################################
# Custom cmake module for CEGUI to find SDL3_image
#
# Set the SDL3IMAGEDIR environment variable or CMAKE_PREFIX_PATH to the
# SDL3_image folder if it is not in a default location.
################################################################################
include(FindPackageHandleStandardArgs)

if (CMAKE_SIZEOF_VOID_P EQUAL 8)
    set (_SDL3IMAGE_VC_LIB lib/x64)
else()
    set (_SDL3IMAGE_VC_LIB lib/x86)
endif()

find_path(SDL3IMAGE_H_PATH NAMES SDL3_image/SDL_image.h HINTS ENV SDL3IMAGEDIR ENV SDL3DIR PATH_SUFFIXES include)
find_library(SDL3IMAGE_LIB NAMES SDL3_image HINTS ENV SDL3IMAGEDIR ENV SDL3DIR PATH_SUFFIXES ${_SDL3IMAGE_VC_LIB} lib64 lib)
mark_as_advanced(SDL3IMAGE_H_PATH SDL3IMAGE_LIB)
unset (_SDL3IMAGE_VC_LIB)

find_package_handle_standard_args(SDL3_image DEFAULT_MSG SDL3IMAGE_LIB SDL3IMAGE_H_PATH)

# set up output vars
set (SDL3IMAGE_FOUND ${SDL3_image_FOUND})
if (SDL3IMAGE_FOUND)
    set (SDL3IMAGE_INCLUDE_DIR ${SDL3IMAGE_H_PATH})
    set (SDL3IMAGE_LIBRARIES ${SDL3IMAGE_LIB})
else()
    set (SDL3IMAGE_INCLUDE_DIR)
    set (SDL3IMAGE_LIBRARIES)
endif()
