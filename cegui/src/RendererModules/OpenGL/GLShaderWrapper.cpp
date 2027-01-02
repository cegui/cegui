/***********************************************************************
    created:    23rd September 2013
    author:     Lukas Meindl
*************************************************************************/
/***************************************************************************
 *   Copyright (C) 2004 - 2013 Paul D Turner & The CEGUI Development Team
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
#include "CEGUI/RendererModules/OpenGL/GLShaderWrapper.h"
#include "CEGUI/RendererModules/OpenGL/GLRenderer.h"
#include "CEGUI/RendererModules/OpenGL/Texture.h"
#include "CEGUI/ShaderParameterBindings.h"

namespace CEGUI
{

//----------------------------------------------------------------------------//
OpenGLShaderWrapper::OpenGLShaderWrapper()
{
}

//----------------------------------------------------------------------------//
OpenGLShaderWrapper::~OpenGLShaderWrapper()
{
}

//----------------------------------------------------------------------------//
void OpenGLShaderWrapper::prepareForRendering(const ShaderParameterBindings* shaderParameterBindings)
{
    bool is_textured = false;

    shaderParameterBindings->forEachParameter([&](const std::string&, const ShaderParameter& parameter)
    {
        if (parameter.getType() != ShaderParamType::Texture)
            return;

        const auto texture = static_cast<const OpenGLTexture*>(static_cast<const ShaderParameterTexture&>(parameter).d_parameterValue);
        glActiveTexture(GL_TEXTURE0);
        glClientActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, texture ? texture->getOpenGLTexture() : 0);
        is_textured = true;
    });

    if(is_textured)
    {
        glEnableClientState(GL_TEXTURE_COORD_ARRAY);
        glEnable(GL_TEXTURE_2D);
    }
    else
    {
        glDisableClientState(GL_TEXTURE_COORD_ARRAY);
        glDisable(GL_TEXTURE_2D);
    }
}

//----------------------------------------------------------------------------//
}

