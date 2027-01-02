/***********************************************************************
    created:    Thue May 16 2006
    author:     Olivier Delannoy 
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
#include "CEGUI/XMLSerializer.h"
#include <iostream>

namespace CEGUI 
{
XMLSerializer::XMLSerializer(OutStream& out, size_t indentSpace)
    : d_error(false), d_tagCount(0), d_depth(0), d_indentSpace(indentSpace), 
      d_needClose(false), d_lastIsText(false), d_stream(out)
{
    d_stream << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>" << std::endl;
    d_error = ! d_stream;
}

XMLSerializer::~XMLSerializer(void)
{
    if (!d_error || !d_tagStack.empty())
    {
        d_stream << std::endl;
    }
}



XMLSerializer& XMLSerializer::openOptionalTag(const String& name)
{
    if (!d_error)
        d_pendingTags.push_back({name, {}});
    return *this;
}

bool XMLSerializer::closeOptionalTag()
{
    if (!d_pendingTags.empty())
    {
        d_pendingTags.pop_back();
        return false;
    }

    closeTag();
    return !d_error;
}

void XMLSerializer::flushPendingTags()
{
    if (d_pendingTags.empty())
        return;

    auto pending = std::move(d_pendingTags);
    d_pendingTags.clear();
    for (const auto& tag : pending)
    {
        openTag(tag.name);
        for (const auto& attr : tag.attributes)
            attribute(attr.first, attr.second);
    }
}

XMLSerializer& XMLSerializer::openTag(const String& name)
{
    if (! d_error)
    {
        flushPendingTags();
        ++d_tagCount;
        if (d_needClose)
        {
            d_stream << '>';	  
        }
        if (!d_lastIsText)
        {
            d_stream << '\n';
            indentLine();
        }
        d_stream << '<' << name << ' ';
        d_tagStack.push_back(name);
        ++d_depth;
        d_needClose = true;
        d_lastIsText = false;
        d_error = ! d_stream;
    }
    return *this;
}

XMLSerializer& XMLSerializer::closeTag(void)
{
    if (! d_error && ! d_tagStack.empty())
    {
        const String back = d_tagStack.back();
        --d_depth;
        if (d_needClose)
        {
            d_stream << "/>";
        }
        else if (! d_lastIsText)
        {
            d_stream << '\n';
            indentLine();
            d_stream << "</" << back << '>';
        }
        else
        {
            d_stream << "</" << back << '>';
        }
        d_lastIsText = false;
        d_needClose = false;
        d_tagStack.pop_back();
        d_error = ! d_stream;
    }
    return *this;
}


XMLSerializer& XMLSerializer::attribute(const String& name, const String& value)
{
    if (!d_pendingTags.empty())
    {
        if (!d_error)
            d_pendingTags.back().attributes.emplace_back(name, value);
        return *this;
    }

    if (!d_needClose)
    {
        d_error = true;
    }
    if (!d_error)
    {
        d_stream << name << "=\""
            << convertEntityInAttribute(value)
            << "\" ";
        d_lastIsText = false;
        d_error = ! d_stream;
    }
    return *this;
}


XMLSerializer& XMLSerializer::text(const String& text)
{
    if (! d_error)
    {
        flushPendingTags();
        if (d_needClose)
        {
            d_stream << '>';
            d_needClose = false;
        }
        d_stream << convertEntityInText(text);
        d_lastIsText = true;
        d_error = ! d_stream;
    }
    return *this;
}

unsigned int XMLSerializer::getTagCount() const
{
    return d_tagCount;
}

void XMLSerializer::indentLine(void)
{
    static constexpr char spaces[] =
        "                                                                ";
    constexpr size_t chunkMax = sizeof(spaces) - 1;
    size_t remaining = d_depth * d_indentSpace;
    while (remaining > 0)
    {
        const size_t chunk = remaining < chunkMax ? remaining : chunkMax;
        d_stream.write(spaces, static_cast<std::streamsize>(chunk));
        remaining -= chunk;
    }
}

String XMLSerializer::convertEntityInText(const String& text)
{
    if (text.find_first_of("<>&'\"") == String::npos)
        return text;

    String res;
    res.reserve(text.size()*2);
    const String::const_iterator iterEnd = text.end();
    for (String::const_iterator iter = text.begin(); iter != iterEnd ; ++iter)
    {
        switch(*iter)
        {  
            case '<':
                res += "&lt;";
                break;
      
            case '>':
                res += "&gt;";
                break;
        
            case '&':
                res += "&amp;";
                break;
        
            case '\'':
                res += "&apos;";
                break;

            case '"':
                res += "&quot;";
                break;
      
            default:
                res += *iter;
        }
    }
    return res;
}

String XMLSerializer::convertEntityInAttribute(const String& attributeValue)
{
    if (attributeValue.find_first_of("<>&'\"\n") == String::npos)
        return attributeValue;

    // Reserve a lot of space 
    String res;
    res.reserve(attributeValue.size()*2);
    const String::const_iterator iterEnd = attributeValue.end();
    for (String::const_iterator iter = attributeValue.begin(); iter != iterEnd ; ++iter)
    {
        switch(*iter)
        {  
            case '<':
                res += "&lt;";
                break;
      
            case '>':
                res += "&gt;";
                break;
        
            case '&':
                res += "&amp;";
                break;
        
            case '\'':
                res += "&apos;";
                break;

            case '"':
                res += "&quot;";
                break;
      
            case '\n':
                res += "&#10;";
                break;

            default:
                res += *iter;
        }
    }

    return res;
}

} // End of CEGUI Namespace 
