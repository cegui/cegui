cegui_add_test_executable_with_extra_files(CEGUIOpenGL3Tests "" "../renderer/RendererTest.cpp")

cegui_target_link_libraries(${CEGUI_TARGET_NAME} ${CEGUI_OPENGL_RENDERER_LIBNAME})
cegui_add_dependency(${CEGUI_TARGET_NAME} GLM)
cegui_add_dependency(${CEGUI_TARGET_NAME} EPOXY)
