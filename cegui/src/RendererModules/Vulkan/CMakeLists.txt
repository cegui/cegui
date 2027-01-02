set (CEGUI_TARGET_NAME ${CEGUI_VULKAN_RENDERER_LIBNAME})

cegui_gather_files()
cegui_add_library(${CEGUI_TARGET_NAME} CORE_SOURCE_FILES CORE_HEADER_FILES)

cegui_add_dependency(${CEGUI_TARGET_NAME} GLM)
# Only the headers because the application gives the functions of the Vulkan library to the renderer
foreach (_TARGET ${CEGUI_TARGET_NAME} ${CEGUI_TARGET_NAME}_Static)
    if (TARGET ${_TARGET})
        target_include_directories(${_TARGET} SYSTEM PUBLIC ${Vulkan_INCLUDE_DIR})
    endif()
endforeach()

cegui_target_link_libraries(${CEGUI_TARGET_NAME} ${CEGUI_BASE_LIBNAME})
