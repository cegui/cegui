/***********************************************************************
    created:    18th July 2013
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
#include "CEGUI/ShaderParameterBindings.h"
#include "CEGUI/Exceptions.h"

#include <type_traits>

namespace CEGUI
{

//----------------------------------------------------------------------------//
bool ShaderParameterFloat::equal(const ShaderParameter* other_parameter) const
{
    return getType() == other_parameter->getType() &&
        d_parameterValue == static_cast<const ShaderParameterFloat*>(other_parameter)->d_parameterValue;
}

//----------------------------------------------------------------------------//
void ShaderParameterFloat::takeOverParameterValue(const ShaderParameter* other_parameter)
{
    if (getType() == other_parameter->getType())
        d_parameterValue = static_cast<const ShaderParameterFloat*>(other_parameter)->d_parameterValue;
}

//----------------------------------------------------------------------------//
bool ShaderParameterInt::equal(const ShaderParameter* other_parameter) const
{
    return getType() == other_parameter->getType() &&
        d_parameterValue == static_cast<const ShaderParameterInt*>(other_parameter)->d_parameterValue;
}

//----------------------------------------------------------------------------//
void ShaderParameterInt::takeOverParameterValue(const ShaderParameter* other_parameter)
{
    if (getType() == other_parameter->getType())
        d_parameterValue = static_cast<const ShaderParameterInt*>(other_parameter)->d_parameterValue;
}

//----------------------------------------------------------------------------//
bool ShaderParameterTexture::equal(const ShaderParameter* other_parameter) const
{
    return getType() == other_parameter->getType() &&
        d_parameterValue == static_cast<const ShaderParameterTexture*>(other_parameter)->d_parameterValue;
}

//----------------------------------------------------------------------------//
void ShaderParameterTexture::takeOverParameterValue(const ShaderParameter* other_parameter)
{
    if (getType() == other_parameter->getType())
        d_parameterValue = static_cast<const ShaderParameterTexture*>(other_parameter)->d_parameterValue;
}

//----------------------------------------------------------------------------//
bool ShaderParameterMatrix::equal(const ShaderParameter* other_parameter) const
{
    return getType() == other_parameter->getType() &&
        d_parameterValue == static_cast<const ShaderParameterMatrix*>(other_parameter)->d_parameterValue;
}

//----------------------------------------------------------------------------//
void ShaderParameterMatrix::takeOverParameterValue(const ShaderParameter* other_parameter)
{
    if (getType() == other_parameter->getType())
        d_parameterValue = static_cast<const ShaderParameterMatrix*>(other_parameter)->d_parameterValue;
}

//----------------------------------------------------------------------------//
const std::string ShaderParameterBindings::MainTextureName("texture0");
const std::string ShaderParameterBindings::BandTextureName("bandTexture");
const std::string ShaderParameterBindings::ModelViewProjMatrixName("modelViewProjMatrix");
const std::string ShaderParameterBindings::AlphaFactorName("alphaFactor");

//----------------------------------------------------------------------------//
ShaderParameterBindings::~ShaderParameterBindings()
{
    for (auto& pair : d_shaderParameterBindings)
        delete pair.second;
}

//----------------------------------------------------------------------------//
template <typename Function>
bool ShaderParameterBindings::visitDirectParameter(const std::string& name, Function&& function)
{
    if (name == MainTextureName)
        function(d_mainTexture);
    else if (name == BandTextureName)
        function(d_bandTexture);
    else if (name == ModelViewProjMatrixName)
        function(d_modelViewProjMatrix);
    else if (name == AlphaFactorName)
        function(d_alphaFactor);
    else
        return false;

    return true;
}

//----------------------------------------------------------------------------//
void ShaderParameterBindings::removeParameter(const std::string& parameter_name)
{
    if (visitDirectParameter(parameter_name, [](auto& direct) { direct.d_isSet = false; }))
        return;

    auto it = d_shaderParameterBindings.find(parameter_name);
    if (it != d_shaderParameterBindings.end())
    {
        delete it->second;
        d_shaderParameterBindings.erase(it);
    }
}

//----------------------------------------------------------------------------//
void ShaderParameterBindings::setNewParameter(const std::string& parameter_name, ShaderParameter* shader_parameter)
{
    auto it = d_shaderParameterBindings.find(parameter_name);
    if (it != d_shaderParameterBindings.end())
    {
        delete it->second;
        it->second = shader_parameter;
    }
    else
    {
        d_shaderParameterBindings.emplace(parameter_name, shader_parameter);
    }
}

//----------------------------------------------------------------------------//
template <typename Parameter, typename Value>
void ShaderParameterBindings::setParameterValue(const std::string& name, const Value& value)
{
    const bool isDirect = visitDirectParameter(name, [&](auto& direct)
    {
        if constexpr (std::is_same_v<decltype(direct.d_parameter), Parameter>)
            direct.set(value);
        else
            throw InvalidRequestException("The shader parameter '" + name + "' has another type.");
    });
    if (isDirect)
        return;

    if (auto parameter = dynamic_cast<Parameter*>(getParameter(name)))
        parameter->d_parameterValue = value;
    else
        setNewParameter(name, new Parameter(value));
}

//----------------------------------------------------------------------------//
void ShaderParameterBindings::setParameter(const std::string& parameter_name, const glm::mat4& matrix)
{
    setParameterValue<ShaderParameterMatrix>(parameter_name, matrix);
}

//----------------------------------------------------------------------------//
void ShaderParameterBindings::setParameter(const std::string& parameter_name, const Texture* texture)
{
    setParameterValue<ShaderParameterTexture>(parameter_name, texture);
}

//----------------------------------------------------------------------------//
void ShaderParameterBindings::setParameter(const std::string& parameter_name, float fvalue)
{
    setParameterValue<ShaderParameterFloat>(parameter_name, fvalue);
}

//----------------------------------------------------------------------------//
void ShaderParameterBindings::setParameter(const std::string& parameter_name, int value)
{
    setParameterValue<ShaderParameterInt>(parameter_name, value);
}

//----------------------------------------------------------------------------//
ShaderParameter* ShaderParameterBindings::getParameter(const std::string& parameter_name)
{
    ShaderParameter* direct_parameter = nullptr;
    if (visitDirectParameter(parameter_name, [&](auto& direct) { direct_parameter = direct.d_isSet ? &direct.d_parameter : nullptr; }))
        return direct_parameter;

    auto it = d_shaderParameterBindings.find(parameter_name);
    return (it != d_shaderParameterBindings.end()) ? it->second : nullptr;
}

}
