################################################################################
# Custom cmake module for CEGUI to find PCRE2
################################################################################
include(FindPackageHandleStandardArgs)

find_path(PCRE2_H_PATH NAMES pcre2.h)
find_library(PCRE2_LIB NAMES pcre2-8 PATH_SUFFIXES dynamic/${CEGUI_ARCH_SUFFIX})
find_library(PCRE2_LIB_DBG NAMES pcre2-8d PATH_SUFFIXES dynamic/${CEGUI_ARCH_SUFFIX})
mark_as_advanced(PCRE2_H_PATH PCRE2_LIB PCRE2_LIB_DBG)

if (WIN32 OR APPLE)
    find_library(PCRE2_LIB_STATIC NAMES pcre2-8-static pcre2-8 PATH_SUFFIXES static/${CEGUI_ARCH_SUFFIX})
    find_library(PCRE2_LIB_STATIC_DBG NAMES pcre2-8-staticd pcre2-8d PATH_SUFFIXES static/${CEGUI_ARCH_SUFFIX})
    set(PCRE2_DEFINITIONS_STATIC "PCRE2_STATIC" CACHE STRING "preprocessor definitions")
    mark_as_advanced(PCRE2_DEFINITIONS_STATIC PCRE2_LIB_STATIC PCRE2_LIB_STATIC_DBG)
endif()

cegui_find_package_handle_standard_args(PCRE2 PCRE2_LIB PCRE2_H_PATH)

# set up output vars
if (PCRE2_FOUND)
    set (PCRE2_INCLUDE_DIR ${PCRE2_H_PATH})
    set (PCRE2_LIBRARIES ${PCRE2_LIB})

    if (PCRE2_LIB_DBG)
        set (PCRE2_LIBRARIES_DBG ${PCRE2_LIB_DBG})
    endif()

    if (PCRE2_LIB_STATIC)
        set (PCRE2_LIBRARIES_STATIC ${PCRE2_LIB_STATIC})
    endif()

    if (PCRE2_LIB_STATIC_DBG)
        set (PCRE2_LIBRARIES_STATIC_DBG ${PCRE2_LIB_STATIC_DBG})
    endif()
else()
    set (PCRE2_INCLUDE_DIR)
    set (PCRE2_LIBRARIES)
    set (PCRE2_LIBRARIES_DBG)
    set (PCRE2_LIBRARIES_STATIC)
    set (PCRE2_LIBRARIES_STATIC_DBG)
endif()
