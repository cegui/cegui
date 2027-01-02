cegui_add_test_executable_with_extra_files(CEGUIVulkanTests "" "../renderer/RendererTest.cpp")

cegui_target_link_libraries(${CEGUI_TARGET_NAME} ${CEGUI_VULKAN_RENDERER_LIBNAME})
target_include_directories(${CEGUI_TARGET_NAME} SYSTEM PRIVATE ${Vulkan_INCLUDE_DIR})
target_link_libraries(${CEGUI_TARGET_NAME} ${Vulkan_LIBRARY})
cegui_add_dependency(${CEGUI_TARGET_NAME} GLM)
