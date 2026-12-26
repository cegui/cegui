set( CEGUI_TARGET_NAME ${CEGUI_SDL3_IMAGECODEC_LIBNAME} )

cegui_gather_files()
cegui_add_loadable_module(${CEGUI_TARGET_NAME} CORE_SOURCE_FILES CORE_HEADER_FILES)
cegui_add_dependency(${CEGUI_TARGET_NAME} SDL3)
if (CEGUI_USE_SDL3_IMAGE)
    add_definitions( -DCEGUI_USE_SDL3_IMAGE )
    cegui_add_dependency(${CEGUI_TARGET_NAME} SDL3IMAGE)
endif()

cegui_target_link_libraries(${CEGUI_TARGET_NAME} ${CEGUI_BASE_LIBNAME})
