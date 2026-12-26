/***********************************************************************
    created:    Sat Mar 12 2005
    author:     Paul D Turner
*************************************************************************/
/***************************************************************************
 *   Copyright (C) 2004 - 2006 Paul D Turner & The CEGUI Development Team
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
#include "CEGUI/XMLAttributes.h"
#include "CEGUI/Exceptions.h"
#include "CEGUI/SharedStringStream.h"
#include <algorithm>
#include <charconv>

namespace CEGUI
{
    void XMLAttributes::add(const String& attrName, const String& attrValue)
    {
        for (auto& kv : d_attrs)
        {
            if (kv.first == attrName)
            {
                kv.second = attrValue;
                return;
            }
        }
        d_attrs.emplace_back(attrName, attrValue);
    }

    void XMLAttributes::remove(const String& attrName)
    {
        auto pos = std::find_if(d_attrs.begin(), d_attrs.end(),
            [&attrName](const auto& kv) { return kv.first == attrName; });

        if (pos != d_attrs.end())
            d_attrs.erase(pos);
    }

    bool XMLAttributes::exists(const String& attrName) const
    {
        for (const auto& kv : d_attrs)
            if (kv.first == attrName)
                return true;
        return false;
    }

    size_t XMLAttributes::getCount(void) const
    {
        return d_attrs.size();
    }

    const String& XMLAttributes::getName(size_t index) const
    {
        if (index >= d_attrs.size())
        {
            throw InvalidRequestException(
                "The specified index is out of range for this XMLAttributes block.");
        }

        return d_attrs[index].first;
    }

    const String& XMLAttributes::getValue(size_t index) const
    {
        if (index >= d_attrs.size())
        {
            throw InvalidRequestException(
                "The specified index is out of range for this XMLAttributes block.");
        }

        return d_attrs[index].second;
    }

    const String& XMLAttributes::getValue(const String& attrName) const
    {
        for (const auto& kv : d_attrs)
            if (kv.first == attrName)
                return kv.second;

        throw UnknownObjectException(
            "no value exists for an attribute named '" + attrName + "'.");
    }

    String XMLAttributes::getValueAsString(const String& attrName, const String& def) const
    {
        for (const auto& kv : d_attrs)
            if (kv.first == attrName)
                return kv.second;
        return def;
    }


    bool XMLAttributes::getValueAsBool(const String& attrName, bool def) const
    {
        for (const auto& kv : d_attrs)
        {
            if (kv.first == attrName)
            {
                const String& val = kv.second;
                if (val == "false" || val == "False" || val == "0")
                    return false;
                if (val == "true" || val == "True" || val == "1")
                    return true;
                throw InvalidRequestException(
                    "failed to convert attribute '" + attrName + "' with value '" + val + "' to bool.");
            }
        }
        return def;
    }

    int XMLAttributes::getValueAsInteger(const String& attrName, int def) const
    {
        for (const auto& kv : d_attrs)
        {
            if (kv.first == attrName)
            {
                const String& valStr = kv.second;
#if (CEGUI_STRING_CLASS == CEGUI_STRING_CLASS_ASCII) || (CEGUI_STRING_CLASS == CEGUI_STRING_CLASS_UTF_8)
                const char* begin = valStr.data();
                const char* end = begin + valStr.size();
#elif CEGUI_STRING_CLASS == CEGUI_STRING_CLASS_UTF_32
                const std::string utf8 = String::convertUtf32ToUtf8(valStr.getString());
                const char* begin = utf8.data();
                const char* end = begin + utf8.size();
#endif
                while (begin < end && (*begin == ' ' || *begin == '\t'))
                    ++begin;
                if (begin < end && *begin == '+')
                    ++begin;
                int val = 0;
                const auto res = std::from_chars(begin, end, val);
                if (res.ec == std::errc() && res.ptr == end)
                    return val;

                throw InvalidRequestException(
                    "failed to convert attribute '" + attrName + "' with value '" + valStr + "' to integer.");
            }
        }
        return def;
    }

    float XMLAttributes::getValueAsFloat(const String& attrName, float def) const
    {
        for (const auto& kv : d_attrs)
        {
            if (kv.first == attrName)
            {
                const String& valStr = kv.second;
#if defined(__cpp_lib_to_chars) && __cpp_lib_to_chars >= 201611L
#if (CEGUI_STRING_CLASS == CEGUI_STRING_CLASS_ASCII) || (CEGUI_STRING_CLASS == CEGUI_STRING_CLASS_UTF_8)
                const char* begin = valStr.data();
                const char* end = begin + valStr.size();
#elif CEGUI_STRING_CLASS == CEGUI_STRING_CLASS_UTF_32
                const std::string utf8 = String::convertUtf32ToUtf8(valStr.getString());
                const char* begin = utf8.data();
                const char* end = begin + utf8.size();
#endif
                while (begin < end && (*begin == ' ' || *begin == '\t'))
                    ++begin;
                if (begin < end && *begin == '+')
                    ++begin;
                float val = 0.0f;
                const auto res = std::from_chars(begin, end, val);
                if (res.ec == std::errc() && res.ptr == end)
                    return val;
#else
                float val;
                std::stringstream& strm = SharedStringstream::GetPreparedStream();
                strm << valStr;
                strm >> val;
                if (!strm.fail() && strm.eof())
                    return val;
#endif
                throw InvalidRequestException(
                    "failed to convert attribute '" + attrName + "' with value '" + valStr + "' to float.");
            }
        }
        return def;
    }

} // End of  CEGUI namespace section
