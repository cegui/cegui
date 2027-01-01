/***********************************************************************
    created:    17th August 2015
    author:     Lukas Meindl (based on code by Paul D Turner)

    purpose:    Implementation of PropertyHelper methods
*************************************************************************/
/***************************************************************************
 *   Copyright (C) 2004 - 2015 Paul D Turner & The CEGUI Development Team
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
#include "CEGUI/PropertyHelper.h"
#include "CEGUI/ImageManager.h"
#include "CEGUI/Image.h"
#include "CEGUI/FontManager.h"
#include "CEGUI/text/Font.h"
#include "CEGUI/Exceptions.h"
#include "CEGUI/StreamHelper.h"
#include "CEGUI/SharedStringStream.h"
#include "CEGUI/AspectMode.h"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <sstream>
#include <type_traits>


namespace CEGUI
{
//! Definitions of static constants
const String PropertyHelper<bool>::ValueTrue("true");
const String PropertyHelper<bool>::ValueFalse("false");

const String PropertyHelper<AspectMode>::Shrink("Shrink");
const String PropertyHelper<AspectMode>::Expand("Expand");
const String PropertyHelper<AspectMode>::AdjustHeight("AdjustHeight");
const String PropertyHelper<AspectMode>::AdjustWidth("AdjustWidth");
const String PropertyHelper<AspectMode>::Ignore("Ignore");

const String PropertyHelper<FontSizeUnit>::Points("Points");
const String PropertyHelper<FontSizeUnit>::Pixels("Pixels");

namespace
{
    //! Helper function for throwing errors
    void throwParsingException(const String& typeName, const String& parsedstring)
    {
        throw InvalidRequestException(
            "PropertyHelper::fromString could not parse the type " + typeName + " from the string: \"" + parsedstring +
            "\"");
    }

    //! Reads the number at the start of \a str, returns false if there is none
    template <typename T>
    bool parseNumber(const String& str, T& val)
    {
#if CEGUI_STRING_CLASS == CEGUI_STRING_CLASS_UTF_32
        const std::string chars = String::convertUtf32ToUtf8(str.getString());
#elif CEGUI_STRING_CLASS == CEGUI_STRING_CLASS_UTF_8
        const std::string& chars = str.getString();
#else
        const std::string& chars = str;
#endif

        val = T{};

// libc++ (macOS, Android), GCC 10 and Visual Studio 2017 do not fully support floats in <charconv>
#ifndef __cpp_lib_to_chars
        if constexpr (std::is_integral_v<T>)
#endif
        {
            const char* const end = chars.data() + chars.size();
            const auto res = std::from_chars(chars.data(), end, val);
            if (res.ec == std::errc() && res.ptr == end)
            {
                // "inf" and "nan" are not allowed
                if constexpr (std::is_integral_v<T>)
                    return true;
                else if (std::isfinite(val))
                    return true;
            }
        }

        // The stream also accepts spaces, a plus sign and text after the number
        std::stringstream& sstream = SharedStringstream::GetPreparedStream(chars);
        sstream >> val;
        return !sstream.fail();
    }

    //! Writes a number, floating point values with up to 8 significant digits
    template <typename T>
    String numberToString(T val)
    {
        char buffer[32];

        if constexpr (std::is_integral_v<T>)
        {
            const auto res = std::to_chars(buffer, buffer + sizeof(buffer), val);
            return String(buffer, static_cast<std::size_t>(res.ptr - buffer));
        }
        else
        {
#ifdef __cpp_lib_to_chars
            const auto res = std::to_chars(buffer, buffer + sizeof(buffer), val, std::chars_format::general, 8);
            return String(buffer, static_cast<std::size_t>(res.ptr - buffer));
#else
            std::stringstream& sstream = SharedStringstream::GetPreparedStream();
            sstream << val;
            return String(sstream.str());
#endif
        }
    }

#ifdef __cpp_lib_to_chars
    /*!
    \brief
        Reads values like "{{0,1},{0.5,2}}". Unusual text makes it fail, so that the slower stream
        can read it or report the error.
    */
    class ValueReader
    {
    public:
        explicit ValueReader(const std::string& str) : d_pos(str.data()), d_end(str.data() + str.size()) {}

        ValueReader& optional(char c)
        {
            skipSpaces();
            if (d_pos != d_end && *d_pos == c)
                ++d_pos;
            return *this;
        }

        ValueReader& mandatory(char c)
        {
            skipSpaces();
            if (d_pos != d_end && *d_pos == c)
                ++d_pos;
            else
                d_valid = false;
            return *this;
        }

        ValueReader& number(float& val)
        {
            skipSpaces();
            const auto res = std::from_chars(d_pos, d_end, val);
            d_pos = res.ptr;
            if (res.ec != std::errc() || !std::isfinite(val) ||
                (d_pos != d_end && *d_pos != ',' && *d_pos != '}' && !isSpace(*d_pos)))
                d_valid = false;
            return *this;
        }

        ValueReader& value(UDim& val) { return optional('{').number(val.d_scale).optional(',').number(val.d_offset).optional('}'); }
        ValueReader& value(UVector2& val) { return optional('{').value(val.d_x).optional(',').value(val.d_y).optional('}'); }
        ValueReader& value(USize& val) { return mandatory('{').value(val.d_width).optional(',').value(val.d_height).optional('}'); }
        ValueReader& value(URect& val) { return optional('{').value(val.d_min).optional(',').value(val.d_max).optional('}'); }

        //! Returns whether the whole text was read
        bool finished()
        {
            skipSpaces();
            return d_valid && d_pos == d_end;
        }

    private:
        static bool isSpace(char c) { return c == ' ' || (c >= '\t' && c <= '\r'); }

        void skipSpaces()
        {
            while (d_pos != d_end && isSpace(*d_pos))
                ++d_pos;
        }

        const char* d_pos;
        const char* const d_end;
        bool d_valid = true;
    };

    //! Writes the same text as the stream operators
    class ValueWriter
    {
    public:
        ValueWriter& text(char c)
        {
            *d_pos++ = c;
            return *this;
        }

        ValueWriter& number(float val)
        {
            d_pos = std::to_chars(d_pos, d_buffer + sizeof(d_buffer), val, std::chars_format::general, 8).ptr;
            return *this;
        }

        ValueWriter& value(const UDim& val) { return text('{').number(val.d_scale).text(',').number(val.d_offset).text('}'); }
        ValueWriter& value(const UVector2& val) { return value(val.d_x).text(',').value(val.d_y); }
        ValueWriter& value(const USize& val) { return text('{').value(val.d_width).text(',').value(val.d_height).text('}'); }
        ValueWriter& value(const URect& val) { return text('{').value(val.d_min).text(',').value(val.d_max).text('}'); }

        String getString() const { return String(d_buffer, static_cast<std::size_t>(d_pos - d_buffer)); }

    private:
        char d_buffer[256]; // enough for the 8 numbers of a URect
        char* d_pos = d_buffer;
    };
#endif

    template <typename T>
    void readValue(std::istream& stream, T& val) { stream >> val; }

    void readValue(std::istream& stream, glm::vec2& val)
    {
        stream >> MandatoryString(" x :") >> val.x >> MandatoryString(" y :") >> val.y;
    }

    void readValue(std::istream& stream, glm::vec3& val)
    {
        stream >> MandatoryString(" x :") >> val.x >> MandatoryString(" y :") >> val.y >> MandatoryString(" z :") >> val.z;
    }

    void readValue(std::istream& stream, glm::quat& val)
    {
        stream >> MandatoryString(" w :") >> val.w >> MandatoryString(" x :") >> val.x >>
            MandatoryString(" y :") >> val.y >> MandatoryString(" z :") >> val.z;
    }

    //! Reads a colour of up to 8 hexadecimal digits, returns false for any other text.
    bool readHexColour(const String& str, Colour& val)
    {
        char buffer[8]; // ARGB
        if (str.size() > sizeof(buffer))
            return false;

        // Other characters of a UTF-32 string should not turn into digits
        std::transform(str.begin(), str.end(), buffer, [](auto c) { return (c > 0 && c < 128) ? static_cast<char>(c) : ' '; });
        const char* const end = buffer + str.size();
        argb_t argb = 0;
        const auto res = std::from_chars(buffer, end, argb, 16);
        if (res.ec != std::errc() || res.ptr != end)
            return false;

        val.setARGB(argb);
        return true;
    }

    String colourToString(const Colour& val)
    {
        char buffer[8];
        char digits[8];
        const auto res = std::to_chars(digits, digits + sizeof(digits), val.getARGB(), 16);
        const auto zeros = sizeof(buffer) - static_cast<std::size_t>(res.ptr - digits);
        std::copy(digits, res.ptr, std::fill_n(buffer, zeros, '0'));
        return String(buffer, sizeof(buffer));
    }

    //! Reads a value, returns false if the text is invalid. An empty text leaves the default in \a val.
    template <typename T>
    bool parseValue(const String& str, T& val)
    {
        if constexpr (std::is_arithmetic_v<T>)
        {
            const bool isZero = std::is_integral_v<T> ?
                ParserHelper::IsEmptyOrContainingSign(str) : ParserHelper::IsEmptyOrContainingOnlyDecimalPointOrSign(str);
            return isZero || parseNumber(str, val);
        }
        else
        {
            if (str.empty())
                return true;

#ifdef __cpp_lib_to_chars
            if constexpr (std::is_same_v<T, UDim> || std::is_same_v<T, UVector2> || std::is_same_v<T, USize> || std::is_same_v<T, URect>)
            {
#if CEGUI_STRING_CLASS == CEGUI_STRING_CLASS_UTF_32
                const std::string chars = String::convertUtf32ToUtf8(str.getString());
#elif CEGUI_STRING_CLASS == CEGUI_STRING_CLASS_UTF_8
                const std::string& chars = str.getString();
#else
                const std::string& chars = str;
#endif
                T result;
                ValueReader reader(chars);
                if (reader.value(result).finished())
                {
                    val = result;
                    return true;
                }
            }
#endif

            if constexpr (std::is_same_v<T, Colour>)
            {
                if (readHexColour(str, val))
                    return true;
            }

            std::stringstream& sstream = SharedStringstream::GetPreparedStream(str);
            readValue(sstream, val);
            return !sstream.fail();
        }
    }

    bool parseValue(const String& str, ColourRect& val)
    {
        if (str.length() == 8)
        {
            Colour colour(0xFF000000);
            if (!parseValue(str, colour))
                return false;
            val = ColourRect(colour);
            return true;
        }

        return parseValue<ColourRect>(str, val);
    }

    bool parseValue(const String& str, glm::quat& val)
    {
        if (str.empty() || str.find('w') != String::npos || str.find('W') != String::npos)
            return parseValue<glm::quat>(str, val);

        // CEGUI takes degrees because it's easier to work with
        glm::vec3 angles(0, 0, 0);
        if (!parseValue(str, angles))
            return false;

        // Angles are negated to be consistent with pre-GLM rotation directions
        val = glm::quat(glm::radians(-angles));
        return true;
    }

    //! Reads a value, throws if the text is invalid
    template <typename T>
    T valueFromString(const String& str, T val)
    {
        if (!parseValue(str, val))
            throwParsingException(PropertyHelper<T>::getDataTypeName(), str);
        return val;
    }

    template <typename T>
    bool isValidValue(const String& str, T val)
    {
        return parseValue(str, val);
    }

    template <typename T>
    String valueToString(const T& val)
    {
#ifdef __cpp_lib_to_chars
        ValueWriter writer;
        return writer.value(val).getString();
#else
        std::stringstream& sstream = SharedStringstream::GetPreparedStream();
        sstream << val;
        return String(sstream.str());
#endif
    }
}

bool ParserHelper::IsEmptyOrContainingOnlyDecimalPointOrSign(const CEGUI::String& text)
{
    if (text.empty())
    {
        return true;
    }

    if (text.length() == 1)
    {
        CEGUI::String::value_type character = text[0];
        if ((character == SharedStringstream::GetDecimalPoint()) ||
            (character == SharedStringstream::GetNegativeSign()) ||
            (character == SharedStringstream::GetPositiveSign()))
        {
            return true;
        }
    }

    return false;
}

bool ParserHelper::IsEmptyOrContainingSign(const CEGUI::String& text)
{
    if (text.empty())
    {
        return true;
    }

    if (text.length() == 1)
    {
        CEGUI::String::value_type character = text[0];
        if ((character == SharedStringstream::GetNegativeSign()) ||
            (character == SharedStringstream::GetPositiveSign()))
        {
            return true;
        }
    }

    return false;
}

const String& PropertyHelper<bool>::getDataTypeName()
{
    static const String type("bool");

    return type;
}

PropertyHelper<bool>::return_type PropertyHelper<bool>::fromString(const String& str)
{
    return (str == ValueTrue || str == "True");
}

bool PropertyHelper<bool>::isValidString(const String& str)
{
    return str == ValueTrue || str == ValueFalse || str == "True" || str == "False";
}

PropertyHelper<bool>::string_return_type PropertyHelper<bool>::toString(pass_type val)
{
    return val ? ValueTrue : ValueFalse;
}

const String& PropertyHelper<AspectMode>::getDataTypeName()
{
    static const String type("AspectMode");

    return type;
}

PropertyHelper<AspectMode>::string_return_type PropertyHelper<AspectMode>::toString(
    PropertyHelper<AspectMode>::pass_type val)
{
    if (val == AspectMode::Ignore)
    {
        return Ignore;
    }
    else if (val == AspectMode::Shrink)
    {
        return Shrink;
    }
    else if (val == AspectMode::Expand)
    {
        return Expand;
    }
    else if (val == AspectMode::AdjustHeight)
    {
        return AdjustHeight;
    }
    else if (val == AspectMode::AdjustWidth)
    {
        return AdjustWidth;
    }
    else
    {
        assert(false && "Invalid aspect mode");
        return Ignore;
    }
}

PropertyHelper<AspectMode>::return_type PropertyHelper<AspectMode>::fromString(const String& str)
{
    if (str == Shrink)
    {
        return AspectMode::Shrink;
    }
    else if (str == Expand)
    {
        return AspectMode::Expand;
    }
    else if (str == AdjustHeight)
    {
        return AspectMode::AdjustHeight;
    }
    else if (str == AdjustWidth)
    {
        return AspectMode::AdjustWidth;
    }
    else
    {
        return AspectMode::Ignore;
    }
}

const String& PropertyHelper<Image*>::getDataTypeName()
{
    static const String type("Image");

    return type;
}

PropertyHelper<Image*>::return_type
PropertyHelper<Image*>::fromString(const String& str)
{
    // handle empty string case
    if (str.empty())
        return nullptr;

    return_type image;

    try
    {
        image = &ImageManager::getSingleton().get(str);
    }
    catch (UnknownObjectException&)
    {
        image = nullptr;
        throwParsingException(getDataTypeName(), str);
    }

    return image;
}

bool PropertyHelper<Image*>::isValidString(const String& str)
{
    return str.empty() || ImageManager::getSingleton().isDefined(str);
}

PropertyHelper<Image*>::string_return_type PropertyHelper<Image*>::toString(
    PropertyHelper<Image*>::pass_type val)
{
    return val ? val->getName() : String("");
}

const String& PropertyHelper<Font*>::getDataTypeName()
{
    static const String type("Font");

    return type;
}

PropertyHelper<Font*>::return_type
PropertyHelper<Font*>::fromString(const String& str)
{
    // handle empty string case
    if (str.empty())
        return nullptr;

    return_type value;
    try
    {
        value = &FontManager::getSingleton().get(str);
    }
    catch (UnknownObjectException&)
    {
        value = nullptr;
        throwParsingException(getDataTypeName(), str);
    }

    return value;
}

bool PropertyHelper<Font*>::isValidString(const String& str)
{
    return str.empty() || FontManager::getSingleton().isDefined(str);
}

PropertyHelper<Font*>::string_return_type PropertyHelper<Font*>::toString(
    PropertyHelper<Font*>::pass_type val)
{
    return val ? val->getName() : String("");
}

const String& PropertyHelper<float>::getDataTypeName()
{
    static const String type("float");

    return type;
}

PropertyHelper<float>::return_type
PropertyHelper<float>::fromString(const String& str)
{
    return valueFromString(str, 0.0f);
}

bool PropertyHelper<float>::isValidString(const String& str)
{
    return isValidValue(str, 0.0f);
}

PropertyHelper<float>::string_return_type PropertyHelper<float>::toString(
    pass_type val)
{
    return numberToString(val);
}

const String& PropertyHelper<UDim>::getDataTypeName()
{
    static const String type("UDim");

    return type;
}

PropertyHelper<UDim>::return_type
PropertyHelper<UDim>::fromString(const String& str)
{
    return valueFromString(str, UDim(0.0f, 0.0f));
}

bool PropertyHelper<UDim>::isValidString(const String& str)
{
    return isValidValue(str, UDim(0.0f, 0.0f));
}

PropertyHelper<UDim>::string_return_type PropertyHelper<UDim>::toString(
    PropertyHelper<UDim>::pass_type val)
{
    return valueToString(val);
}

const String& PropertyHelper<UVector2>::getDataTypeName()
{
    static const String type("UVector2");

    return type;
}

PropertyHelper<UVector2>::return_type
PropertyHelper<UVector2>::fromString(const String& str)
{
    return valueFromString(str, UVector2(UDim(0.0f, 0.0f), UDim(0.0f, 0.0f)));
}

bool PropertyHelper<UVector2>::isValidString(const String& str)
{
    return isValidValue(str, UVector2(UDim(0.0f, 0.0f), UDim(0.0f, 0.0f)));
}

PropertyHelper<UVector2>::string_return_type PropertyHelper<UVector2>::toString(
    PropertyHelper<UVector2>::pass_type val)
{
    return valueToString(val);
}

const String& PropertyHelper<UVector3>::getDataTypeName()
{
    static const String type("UVector3");

    return type;
}

PropertyHelper<UVector3>::return_type
PropertyHelper<UVector3>::fromString(const String& str)
{
    return valueFromString(str, UVector3(UDim(0.0f, 0.0f), UDim(0.0f, 0.0f), UDim(0.0f, 0.0f)));
}

bool PropertyHelper<UVector3>::isValidString(const String& str)
{
    return isValidValue(str, UVector3(UDim(0.0f, 0.0f), UDim(0.0f, 0.0f), UDim(0.0f, 0.0f)));
}

PropertyHelper<UVector3>::string_return_type PropertyHelper<UVector3>::toString(
    PropertyHelper<UVector3>::pass_type val)
{
    std::stringstream& sstream = SharedStringstream::GetPreparedStream();
    sstream << val;

    return String(sstream.str());
}

const String& PropertyHelper<USize>::getDataTypeName()
{
    static const String type("USize");

    return type;
}

PropertyHelper<USize>::return_type
PropertyHelper<USize>::fromString(const String& str)
{
    return valueFromString(str, USize(UDim(0.0f, 0.0f), UDim(0.0f, 0.0f)));
}

bool PropertyHelper<USize>::isValidString(const String& str)
{
    return isValidValue(str, USize(UDim(0.0f, 0.0f), UDim(0.0f, 0.0f)));
}

PropertyHelper<USize>::string_return_type PropertyHelper<USize>::toString(
    pass_type val)
{
    return valueToString(val);
}

const String& PropertyHelper<URect>::getDataTypeName()
{
    static const String type("URect");

    return type;
}

PropertyHelper<URect>::return_type
PropertyHelper<URect>::fromString(const String& str)
{
    return valueFromString(str, URect(UVector2(UDim(0.0f, 0.0f), UDim(0.0f, 0.0f)), UVector2(UDim(0.0f, 0.0f), UDim(0.0f, 0.0f))));
}

bool PropertyHelper<URect>::isValidString(const String& str)
{
    return isValidValue(str, URect(UVector2(UDim(0.0f, 0.0f), UDim(0.0f, 0.0f)), UVector2(UDim(0.0f, 0.0f), UDim(0.0f, 0.0f))));
}

PropertyHelper<URect>::string_return_type PropertyHelper<URect>::toString(
    PropertyHelper<URect>::pass_type val)
{
    return valueToString(val);
}

const String& PropertyHelper<UBox>::getDataTypeName()
{
    static const String type("UBox");

    return type;
}

PropertyHelper<UBox>::return_type
PropertyHelper<UBox>::fromString(const String& str)
{
    return valueFromString(str, UBox(UDim(0.0f, 0.0f), UDim(0.0f, 0.0f), UDim(0.0f, 0.0f), UDim(0.0f, 0.0f)));
}

bool PropertyHelper<UBox>::isValidString(const String& str)
{
    return isValidValue(str, UBox(UDim(0.0f, 0.0f), UDim(0.0f, 0.0f), UDim(0.0f, 0.0f), UDim(0.0f, 0.0f)));
}

PropertyHelper<UBox>::string_return_type PropertyHelper<UBox>::toString(
    PropertyHelper<UBox>::pass_type val)
{
    std::stringstream& sstream = SharedStringstream::GetPreparedStream();
    sstream << val;

    return String(sstream.str());
}

const String& PropertyHelper<ColourRect>::getDataTypeName()
{
    static const String type("ColourRect");

    return type;
}

PropertyHelper<ColourRect>::return_type
PropertyHelper<ColourRect>::fromString(const String& str)
{
    return valueFromString(str, ColourRect(Colour(0xFF000000)));
}

bool PropertyHelper<ColourRect>::isValidString(const String& str)
{
    return isValidValue(str, ColourRect(Colour(0xFF000000)));
}

PropertyHelper<ColourRect>::string_return_type PropertyHelper<ColourRect>::toString(
    PropertyHelper<ColourRect>::pass_type val)
{
    if (val.isMonochromatic())
        return colourToString(val.d_top_left);

    std::stringstream& sstream = SharedStringstream::GetPreparedStream();
    sstream << val;
    return String(sstream.str());
}

const String& PropertyHelper<Colour>::getDataTypeName()
{
    static const String type("Colour");

    return type;
}

PropertyHelper<Colour>::return_type
PropertyHelper<Colour>::fromString(const String& str)
{
    return valueFromString(str, Colour(0xFF000000));
}

bool PropertyHelper<Colour>::isValidString(const String& str)
{
    return isValidValue(str, Colour(0xFF000000));
}

PropertyHelper<Colour>::string_return_type PropertyHelper<Colour>::toString(
    PropertyHelper<Colour>::pass_type val)
{
    return colourToString(val);
}

const String& PropertyHelper<Rectf>::getDataTypeName()
{
    static const String type("Rectf");

    return type;
}

PropertyHelper<Rectf>::return_type
PropertyHelper<Rectf>::fromString(const String& str)
{
    return valueFromString(str, Rectf(0.0f, 0.0f, 0.0f, 0.0f));
}

bool PropertyHelper<Rectf>::isValidString(const String& str)
{
    return isValidValue(str, Rectf(0.0f, 0.0f, 0.0f, 0.0f));
}

PropertyHelper<Rectf>::string_return_type PropertyHelper<Rectf>::toString(
    PropertyHelper<Rectf>::pass_type val)
{
    std::stringstream& sstream = SharedStringstream::GetPreparedStream();
    sstream << val;

    return String(sstream.str());
}

const String& PropertyHelper<Sizef>::getDataTypeName()
{
    static const String type("Sizef");

    return type;
}

PropertyHelper<Sizef>::return_type
PropertyHelper<Sizef>::fromString(const String& str)
{
    return valueFromString(str, Sizef(0.0f, 0.0f));
}

bool PropertyHelper<Sizef>::isValidString(const String& str)
{
    return isValidValue(str, Sizef(0.0f, 0.0f));
}

PropertyHelper<Sizef>::string_return_type PropertyHelper<Sizef>::toString(
    PropertyHelper<Sizef>::pass_type val)
{
    std::stringstream& sstream = SharedStringstream::GetPreparedStream();
    sstream << val;

    return String(sstream.str());
}

const String& PropertyHelper<double>::getDataTypeName()
{
    static const String type("double");

    return type;
}

PropertyHelper<double>::return_type
PropertyHelper<double>::fromString(const String& str)
{
    return valueFromString(str, 0.0);
}

bool PropertyHelper<double>::isValidString(const String& str)
{
    return isValidValue(str, 0.0);
}


PropertyHelper<double>::string_return_type PropertyHelper<double>::toString(
    pass_type val)
{
    return numberToString(val);
}


const String& PropertyHelper<std::int16_t>::getDataTypeName()
{
    static const String type("int16");

    return type;
}

PropertyHelper<std::int16_t>::return_type
PropertyHelper<std::int16_t>::fromString(const String& str)
{
    return valueFromString(str, std::int16_t(0));
}

bool PropertyHelper<std::int16_t>::isValidString(const String& str)
{
    return isValidValue(str, std::int16_t(0));
}


PropertyHelper<std::int16_t>::string_return_type PropertyHelper<std::int16_t>::toString(
    pass_type val)
{
    return numberToString(val);
}


const String& PropertyHelper<std::int32_t>::getDataTypeName()
{
    static const String type("int32");

    return type;
}

PropertyHelper<std::int32_t>::return_type
PropertyHelper<std::int32_t>::fromString(const String& str)
{
    return valueFromString(str, std::int32_t(0));
}

bool PropertyHelper<std::int32_t>::isValidString(const String& str)
{
    return isValidValue(str, std::int32_t(0));
}


PropertyHelper<std::int32_t>::string_return_type PropertyHelper<std::int32_t>::toString(
    PropertyHelper<std::int32_t>::pass_type val)
{
    return numberToString(val);
}

const String& PropertyHelper<std::int64_t>::getDataTypeName()
{
    static const String type("int64");

    return type;
}

PropertyHelper<std::int64_t>::return_type
PropertyHelper<std::int64_t>::fromString(const String& str)
{
    return valueFromString(str, std::int64_t(0));
}

bool PropertyHelper<std::int64_t>::isValidString(const String& str)
{
    return isValidValue(str, std::int64_t(0));
}


PropertyHelper<std::int64_t>::string_return_type PropertyHelper<std::int64_t>::toString(
    PropertyHelper<std::int64_t>::pass_type val)
{
    return numberToString(val);
}


const String& PropertyHelper<std::uint32_t>::getDataTypeName()
{
    static const String type("std::uint32_t");

    return type;
}

PropertyHelper<std::uint32_t>::return_type
PropertyHelper<std::uint32_t>::fromString(const String& str)
{
    return valueFromString(str, std::uint32_t(0));
}

bool PropertyHelper<std::uint32_t>::isValidString(const String& str)
{
    return isValidValue(str, std::uint32_t(0));
}


PropertyHelper<std::uint32_t>::string_return_type PropertyHelper<std::uint32_t>::toString(
    PropertyHelper<std::uint32_t>::pass_type val)
{
    return numberToString(val);
}

const String& PropertyHelper<std::uint64_t>::getDataTypeName()
{
    static const String type("std::uint64_t");

    return type;
}

PropertyHelper<std::uint64_t>::return_type
PropertyHelper<std::uint64_t>::fromString(const String& str)
{
    return valueFromString(str, std::uint64_t(0));
}

bool PropertyHelper<std::uint64_t>::isValidString(const String& str)
{
    return isValidValue(str, std::uint64_t(0));
}


PropertyHelper<std::uint64_t>::string_return_type PropertyHelper<std::uint64_t>::toString(
    PropertyHelper<std::uint64_t>::pass_type val)
{
    return numberToString(val);
}

const String& PropertyHelper<glm::vec2>::getDataTypeName()
{
    static const String type("vec2");

    return type;
}

PropertyHelper<glm::vec2>::return_type
PropertyHelper<glm::vec2>::fromString(const String& str)
{
    return valueFromString(str, glm::vec2(0, 0));
}

bool PropertyHelper<glm::vec2>::isValidString(const String& str)
{
    return isValidValue(str, glm::vec2(0, 0));
}

PropertyHelper<glm::vec2>::string_return_type PropertyHelper<glm::vec2>::toString(
    PropertyHelper<glm::vec2>::pass_type val)
{
    std::stringstream& sstream = SharedStringstream::GetPreparedStream();
    sstream << "x:" << val.x << " y:" << val.y;

    return String(sstream.str());
}

const String& PropertyHelper<glm::vec3>::getDataTypeName()
{
    static const String type("vec3");

    return type;
}

PropertyHelper<glm::vec3>::return_type
PropertyHelper<glm::vec3>::fromString(const String& str)
{
    return valueFromString(str, glm::vec3(0, 0, 0));
}

bool PropertyHelper<glm::vec3>::isValidString(const String& str)
{
    return isValidValue(str, glm::vec3(0, 0, 0));
}

PropertyHelper<glm::vec3>::string_return_type PropertyHelper<glm::vec3>::toString(
    PropertyHelper<glm::vec3>::pass_type val)
{
    std::stringstream& sstream = SharedStringstream::GetPreparedStream();
    sstream << "x:" << val.x << " y:" << val.y << " z:" << val.z;

    return String(sstream.str());
}

const String& PropertyHelper<glm::quat>::getDataTypeName()
{
    static const String type("quat");

    return type;
}

PropertyHelper<glm::quat>::return_type
PropertyHelper<glm::quat>::fromString(const String& str)
{
    return valueFromString(str, glm::quat(1, 0, 0, 0));
}

bool PropertyHelper<glm::quat>::isValidString(const String& str)
{
    return isValidValue(str, glm::quat(1, 0, 0, 0));
}

PropertyHelper<glm::quat>::string_return_type PropertyHelper<glm::quat>::toString(
    pass_type val)
{
    std::stringstream& sstream = SharedStringstream::GetPreparedStream();
    sstream << "w:" << val.w << " x:" << val.x << " y:" << val.y << " z:" << val.z;

    return String(sstream.str());
}

const String& PropertyHelper<String>::getDataTypeName()
{
    static const String type("String");

    return type;
}

PropertyHelper<String>::return_type PropertyHelper<String>::fromString(const String& str)
{
    return str;
}

PropertyHelper<String>::string_return_type PropertyHelper<String>::toString(
    pass_type val)
{
    return val;
}


// Explicit instantiation definitions
template class PropertyHelper<String>;
template class PropertyHelper<float>;
template class PropertyHelper<double>;
template class PropertyHelper<std::int16_t>;
template class PropertyHelper<std::int32_t>;
template class PropertyHelper<std::int64_t>;
template class PropertyHelper<std::uint32_t>;
template class PropertyHelper<std::uint64_t>;
template class PropertyHelper<bool>;
template class PropertyHelper<AspectMode>;
template class PropertyHelper<USize>;
template class PropertyHelper<Sizef>;
template class PropertyHelper<glm::vec2>;
template class PropertyHelper<glm::vec3>;
template class PropertyHelper<glm::quat>;
template class PropertyHelper<Image*>;
template class PropertyHelper<Colour>;
template class PropertyHelper<ColourRect>;
template class PropertyHelper<UDim>;
template class PropertyHelper<UVector2>;
template class PropertyHelper<URect>;
template class PropertyHelper<Rectf>;
template class PropertyHelper<UBox>;
template class PropertyHelper<FontSizeUnit>;
template class PropertyHelper<Font*>;


const String& PropertyHelper<FontSizeUnit>::getDataTypeName()
{
    static const String type("FontSizeUnit");

    return type;
}

PropertyHelper<FontSizeUnit>::string_return_type PropertyHelper<FontSizeUnit>::toString(
    pass_type val)
{
    if (val == FontSizeUnit::Pixels)
    {
        return Pixels;
    }

    if (val == FontSizeUnit::Points)
    {
        return Points;
    }

    assert(false && "Invalid FontSizeUnit specified");
    return Pixels;
}

PropertyHelper<FontSizeUnit>::return_type PropertyHelper<FontSizeUnit>::fromString(const String& str)
{
    if (str == Pixels)
    {
        return FontSizeUnit::Pixels;
    }

    if (str == Points)
    {
        return FontSizeUnit::Points;
    }

    return FontSizeUnit::Pixels;
}

const String& PropertyHelper<HorizontalAlignment>::getDataTypeName()
{
    static String type("HorizontalAlignment");

    return type;
}

PropertyHelper<HorizontalAlignment>::return_type PropertyHelper<HorizontalAlignment>::fromString(
    const String& str)
{
    if (str == "Centre")
    {
        return HorizontalAlignment::Centre;
    }
    else if (str == "Right")
    {
        return HorizontalAlignment::Right;
    }
    else
    {
        return HorizontalAlignment::Left;
    }
}

PropertyHelper<HorizontalAlignment>::string_return_type PropertyHelper<HorizontalAlignment>::toString(
    pass_type val)
{
    if (val == HorizontalAlignment::Centre)
    {
        return "Centre";
    }
    else if (val == HorizontalAlignment::Right)
    {
        return "Right";
    }
    else if (val == HorizontalAlignment::Left)
    {
        return "Left";
    }
    else
    {
        assert(false && "Invalid horizontal alignment");
        return "Centre";
    }
}

const String& PropertyHelper<VerticalAlignment>::getDataTypeName()
{
    static String type("VerticalAlignment");

    return type;
}

PropertyHelper<VerticalAlignment>::return_type PropertyHelper<VerticalAlignment>::fromString(const String& str)
{
    if (str == "Centre")
    {
        return VerticalAlignment::Centre;
    }
    else if (str == "Bottom")
    {
        return VerticalAlignment::Bottom;
    }
    else
    {
        return VerticalAlignment::Top;
    }
}

PropertyHelper<VerticalAlignment>::string_return_type PropertyHelper<VerticalAlignment>::toString(
    pass_type val)
{
    if (val == VerticalAlignment::Centre)
    {
        return "Centre";
    }
    else if (val == VerticalAlignment::Bottom)
    {
        return "Bottom";
    }
    else if (val == VerticalAlignment::Top)
    {
        return "Top";
    }
    else
    {
        assert(false && "Invalid vertical alignment");
        return "Centre";
    }
}

}
