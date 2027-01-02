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
#include <vector>

namespace CEGUI
{
class Renderer;
}

//! Base class to draw with a graphics library without a window or a display. Each test program derives one class from it.
class RendererTestContext
{
public:
    static constexpr int Width = 800;
    static constexpr int Height = 600;

    //! Returns the context of this program.
    static RendererTestContext& instance();

    RendererTestContext() = default;
    virtual ~RendererTestContext() = default;
    RendererTestContext(const RendererTestContext&) = delete;
    RendererTestContext& operator=(const RendererTestContext&) = delete;

    //! Returns false if this computer has no usable graphics card.
    virtual bool isValid() const = 0;
    //! Creates the renderer and CEGUI::System.
    virtual CEGUI::Renderer& createRenderer() = 0;
    virtual void destroyRenderer() = 0;

    //! Starts a black picture, CEGUI can only draw after this.
    virtual void beginPicture() = 0;
    //! Returns the RGBA pixels of the picture, the first row is at the top.
    virtual std::vector<unsigned char> finishPicture() = 0;

    //! Destroys and restores the textures if the renderer supports it.
    virtual void reloadTextures() {}

    //! Returns the number of errors that the graphics library reported since the last call.
    int takeErrorCount()
    {
        const int count = d_errorCount;
        d_errorCount = 0;
        return count;
    }

protected:
    int d_errorCount = 0;
};
