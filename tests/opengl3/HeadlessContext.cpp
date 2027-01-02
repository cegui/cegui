/***************************************************************************
 *   Copyright (C) 2027 Florian Richter
 *
 *   Permission is hereby granted, free of charge, to any person obtaining
 *   a copy of this software and associated documentation files (the
 *   "Software"), to deal in the Software without restriction, including
 *   without limitation the rights to use, copy, modify, merge, publish,
 *   distribute, sublicense, and/or sell copies of the Software, and to
 *   permit persons to whom the Software is furnished to do so, subject to
 *   the following conditions:
 *
 *   The above copyright notice and this permission notice shall be
 *   included in all copies or substantial portions of the Software.
 *
 *   THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,
 *   EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
 *   MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.
 *   IN NO EVENT SHALL THE AUTHORS BE LIABLE FOR ANY CLAIM, DAMAGES OR
 *   OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE,
 *   ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR
 *   OTHER DEALINGS IN THE SOFTWARE.
 ***************************************************************************/
#include "HeadlessContext.h"

#include "CEGUI/CEGUI.h"
#include "CEGUI/RendererModules/OpenGL/GL3Renderer.h"

#include <algorithm>
#include <cstdlib>
#include <iostream>

RendererTestContext& RendererTestContext::instance()
{
    static HeadlessContext context;
    return context;
}

HeadlessContext::HeadlessContext()
{
    if (!epoxy_has_egl_extension(EGL_NO_DISPLAY, "EGL_EXT_platform_device") || !epoxy_has_egl_extension(EGL_NO_DISPLAY, "EGL_EXT_device_enumeration"))
    {
        std::cout << "EGL cannot list the graphics cards" << std::endl;
        return;
    }

    EGLDeviceEXT devices[16];
    EGLint count = 0;
    eglQueryDevicesEXT(16, devices, &count);

    // CEGUI_TEST_EGL_DEVICE is the index of the graphics card, otherwise the first one that works is used
    const char* const wanted = std::getenv("CEGUI_TEST_EGL_DEVICE");
    for (EGLint i = wanted ? std::atoi(wanted) : 0; i < count; ++i)
    {
        if (create(eglGetPlatformDisplayEXT(EGL_PLATFORM_DEVICE_EXT, devices[i], nullptr)))
        {
            std::cout << "Testing OpenGL " << glGetString(GL_VERSION) << " on " << glGetString(GL_RENDERER) << std::endl;
            return;
        }
        if (wanted)
            break;
    }
    std::cout << "No graphics card with OpenGL 3.3 was found" << std::endl;
}

HeadlessContext::~HeadlessContext()
{
    if (!isValid())
        return;

    eglMakeCurrent(d_display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
    eglDestroyContext(d_display, d_context);
    eglDestroySurface(d_display, d_surface);
    eglTerminate(d_display);
}

bool HeadlessContext::create(EGLDisplay display)
{
    if (!eglInitialize(display, nullptr, nullptr))
        return false;

    const EGLint configAttributes[] = { EGL_SURFACE_TYPE, EGL_PBUFFER_BIT, EGL_RENDERABLE_TYPE, EGL_OPENGL_BIT,
        EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8, EGL_STENCIL_SIZE, 8, EGL_NONE };
    const EGLint surfaceAttributes[] = { EGL_WIDTH, Width, EGL_HEIGHT, Height, EGL_NONE };
    const EGLint contextAttributes[] = { EGL_CONTEXT_MAJOR_VERSION, 3, EGL_CONTEXT_MINOR_VERSION, 3,
        EGL_CONTEXT_OPENGL_PROFILE_MASK, EGL_CONTEXT_OPENGL_CORE_PROFILE_BIT, EGL_CONTEXT_OPENGL_DEBUG, EGL_TRUE, EGL_NONE };

    EGLConfig config;
    EGLint configCount = 0;
    EGLContext context = EGL_NO_CONTEXT;
    EGLSurface surface = EGL_NO_SURFACE;
    if (eglBindAPI(EGL_OPENGL_API) && eglChooseConfig(display, configAttributes, &config, 1, &configCount) && configCount)
    {
        surface = eglCreatePbufferSurface(display, config, surfaceAttributes);
        context = eglCreateContext(display, config, EGL_NO_CONTEXT, contextAttributes);
    }
    if (surface == EGL_NO_SURFACE || context == EGL_NO_CONTEXT || !eglMakeCurrent(display, surface, surface, context))
    {
        eglTerminate(display);
        return false;
    }

    d_display = display;
    d_context = context;
    d_surface = surface;

    if (epoxy_gl_version() >= 43 || epoxy_has_gl_extension("GL_KHR_debug"))
    {
        glEnable(GL_DEBUG_OUTPUT);
        glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
        glDebugMessageCallback(&HeadlessContext::onDebugMessage, this);
    }
    return true;
}

CEGUI::Renderer& HeadlessContext::createRenderer()
{
    return CEGUI::OpenGL3Renderer::bootstrapSystem(CEGUI::Sizef(Width, Height));
}

void HeadlessContext::destroyRenderer()
{
    CEGUI::OpenGL3Renderer::destroySystem();
}

void HeadlessContext::beginPicture()
{
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, Width, Height);
    glDisable(GL_SCISSOR_TEST);
    glClearColor(0.f, 0.f, 0.f, 1.f);
    glClear(GL_COLOR_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
}

std::vector<unsigned char> HeadlessContext::finishPicture()
{
    constexpr int rowSize = Width * 4;
    std::vector<unsigned char> pixels(rowSize * Height);
    glReadPixels(0, 0, Width, Height, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());

    // OpenGL begins with the lowest row
    for (int y = 0; y < Height / 2; ++y)
        std::swap_ranges(&pixels[y * rowSize], &pixels[y * rowSize] + rowSize, &pixels[(Height - 1 - y) * rowSize]);
    return pixels;
}

void HeadlessContext::reloadTextures()
{
    auto& renderer = static_cast<CEGUI::OpenGL3Renderer&>(*CEGUI::System::getSingleton().getRenderer());
    renderer.grabTextures();
    renderer.restoreTextures();
}

void APIENTRY HeadlessContext::onDebugMessage(GLenum, GLenum type, GLuint, GLenum, GLsizei, const GLchar* message, const void* context)
{
    if (type != GL_DEBUG_TYPE_ERROR)
        return;

    ++static_cast<HeadlessContext*>(const_cast<void*>(context))->d_errorCount;
    std::cout << "OpenGL error: " << message << std::endl;
}
