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
#pragma once
#include <epoxy/gl.h>
#include <epoxy/egl.h>

//! OpenGL context without a window or a display, shared by all tests
class HeadlessContext
{
public:
    static HeadlessContext& instance();

    ~HeadlessContext();
    HeadlessContext(const HeadlessContext&) = delete;

    //! Returns false if this computer has no usable OpenGL driver.
    bool isValid() const { return d_context != EGL_NO_CONTEXT; }

    //! Returns the number of OpenGL errors since the last reset.
    int getErrorCount() const { return d_errorCount; }
    void resetErrorCount() { d_errorCount = 0; }

private:
    HeadlessContext();

    bool create(EGLDisplay display);
    static void APIENTRY onDebugMessage(GLenum source, GLenum type, GLuint id, GLenum severity, GLsizei length,
        const GLchar* message, const void* context);

    EGLDisplay d_display = EGL_NO_DISPLAY;
    EGLContext d_context = EGL_NO_CONTEXT;
    EGLSurface d_surface = EGL_NO_SURFACE;
    int d_errorCount = 0;
};
