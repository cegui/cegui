/***********************************************************************
    created:    18th July 2013
    author:     Lukas Meindl
    edited:     David Reepmeyer (GLES2/3 support)
*************************************************************************/
/***************************************************************************
*   Copyright (C) 2004 - 2012 Paul D Turner & The CEGUI Development Team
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
#ifndef _CEGUIOpenGLBaseShaderWrapper_h_
#define _CEGUIOpenGLBaseShaderWrapper_h_

#include "RendererBase.h"

#include "CEGUI/ShaderWrapper.h"
#include <string>

#if defined(_MSC_VER)
#   pragma warning(push)
#   pragma warning(disable : 4251)
#endif

// Start of CEGUI namespace section
namespace CEGUI
{
    class OpenGLBaseShader;
    class ShaderParameterBindings;
    class OpenGLBaseStateChangeWrapper;
    class ShaderParameter;

class OPENGL_GUIRENDERER_API OpenGLBaseShaderWrapper : public ShaderWrapper
{
public:
    OpenGLBaseShaderWrapper(OpenGLBaseShader& shader, OpenGLBaseStateChangeWrapper* stateChangeWrapper);
    OpenGLBaseShaderWrapper(const OpenGLBaseShaderWrapper&) = delete;

    ~OpenGLBaseShaderWrapper();

    //Implementation of ShaderWrapper interface
    void prepareForRendering(const ShaderParameterBindings* shaderParameterBindings) override;

    //! Adds a shader attribute variable to the list of variables
    void addAttributeVariable(const std::string& attributeName);
    //! Adds a shader uniform variable to the list of variables
    void addUniformVariable(const std::string& uniformName);
    //! Adds a shader attribute variable to the list of variables
    void addTextureUniformVariable(const std::string& uniformName, GLint textureUnitIndex);

    GLint getAttributeLocation(const std::string& attributeName) const;
    GLint getUniformLocation(const std::string& uniformName) const;

protected:
    //! The underlying GLSL shader that this class wraps the access to
    OpenGLBaseShader& d_shader;
    //! A map of parameter names and the related uniform variable locations
    std::map<std::string, GLint> d_uniformVariables;
    //! A map of parameter names and the related attribute variable locations
    std::map<std::string, GLint> d_attributeVariables;
    //! OpenGL state change wrapper
    OpenGLBaseStateChangeWrapper* d_glStateChangeWrapper;
    //! Last states of the set shader parameters, without those that ShaderParameterBindings stores directly
    std::map<std::string, ShaderParameter*> d_shaderParameterStates;

    //! A uniform variable that is only sent to OpenGL if it changes
    template <typename Value>
    struct CachedUniform
    {
        //! Remembers the value and returns whether it has to be sent, which is never the case if the shader does not use it.
        bool change(const Value& value)
        {
            if (d_location == -1 || (d_isSent && d_value == value))
                return false;
            d_value = value;
            d_isSent = true;
            return true;
        }

        //! -1 if the shader does not use it
        GLint d_location = -1;
        Value d_value{};
        bool d_isSent = false;
    };

    //! Sends the parameters that ShaderParameterBindings stores directly.
    void prepareDirectParameters(const ShaderParameterBindings& bindings);
    void bindTexture(GLint textureUnit, const Texture* texture);

    CachedUniform<glm::mat4> d_modelViewProjMatrix;
    CachedUniform<float> d_alphaFactor;
    //! Texture unit of the main texture, -1 if the shader has none
    GLint d_mainTextureUnit = -1;
    //! Texture unit of the band texture of DefaultShaderType::CurveText, -1 for other shaders
    GLint d_bandTextureUnit = -1;
};


}

#endif

