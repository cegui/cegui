/***********************************************************************
    created:    30/5/2004
    author:     Paul D Turner

    purpose:    Implementation of text support class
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
#include "CEGUI/text/TextUtils.h"
#include <algorithm>
#include <type_traits>

namespace CEGUI
{
const String TextUtils::DefaultWhitespace(" \n\t\r");
const String TextUtils::DefaultAlphanumerical("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ1234567890");
const std::u32string TextUtils::UTF32_NEWLINE_CHARACTERS(U"\n\r\x85\x2028\x2029");
const std::u32string TextUtils::UTF32_WHITESPACE_CHARACTERS(U" \t");
const std::u32string TextUtils::UTF32_NON_BREAKABLE_CHARACTERS(U"\xA0\x202F\x2007\x2060");

// Very rough approximation of https://unicode.org/reports/tr29
const std::u32string TextUtils::UTF32_WORDBREAK_CHARACTERS(U".;,:!?+-*|&/\\\xA0"
    U"\x2000\x2001\x2002\x2003\x2004\x2005\x2006\x2007\x2008\x2009\x200A\x2018\x2019"
    U"\x2024\x2027\x205F\x3000\xFE52\xFF07\xFF0E\x00B7\x0387\x055F\x05F4\xFE13\xFE55"
    U"\x066C\xFF1A\xFE50\xFE54\xFF0C\xFF1B");

/*************************************************************************
    return a String containing the the next word in a String.
*************************************************************************/
String TextUtils::getNextWord(const String& str, String::size_type start_idx, const String& delimiters)
{
    String::size_type   word_start = str.find_first_not_of(delimiters, start_idx);

    if (word_start == String::npos)
    {
        word_start = start_idx;
    }

    String::size_type   word_end = str.find_first_of(delimiters, word_start);

    if (word_end == String::npos)
    {
        word_end = str.length();
    }

    return str.substr(start_idx, (word_end - start_idx));
}

//----------------------------------------------------------------------------//
// True for letters, digits and all non-ASCII characters
static bool isWordCharacter(String::value_type ch)
{
    return static_cast<std::make_unsigned_t<String::value_type>>(ch) >= 0x80 ||
        String::npos != TextUtils::DefaultAlphanumerical.find(ch);
}

static bool isWhitespaceCharacter(String::value_type ch)
{
    return String::npos != TextUtils::DefaultWhitespace.find(ch);
}

//----------------------------------------------------------------------------//
String::size_type TextUtils::getWordStartIndex(const String& str, String::size_type idx)
{
    idx = std::min(idx, str.size());
    while (idx > 0 && isWhitespaceCharacter(str[idx - 1]))
        --idx;

    if (!idx)
        return 0;

    if (isWordCharacter(str[idx - 1]))
    {
        while (idx > 0 && isWordCharacter(str[idx - 1]))
            --idx;
    }
    else
    {
        while (idx > 0 && !isWordCharacter(str[idx - 1]) && !isWhitespaceCharacter(str[idx - 1]))
            --idx;
    }

    return idx;
}

//----------------------------------------------------------------------------//
String::size_type TextUtils::getWordEndIndex(const String& str, String::size_type idx)
{
    const auto strLen = str.size();
    if (idx >= strLen)
        return strLen;

    if (isWordCharacter(str[idx]))
    {
        while (idx < strLen && isWordCharacter(str[idx]))
            ++idx;
    }
    else
    {
        while (idx < strLen && !isWordCharacter(str[idx]) && !isWhitespaceCharacter(str[idx]))
            ++idx;
    }

    return idx;
}

//----------------------------------------------------------------------------//
String::size_type TextUtils::getNextWordStartIndex(const String& str, String::size_type idx)
{
    const auto wordEndIdx = getWordEndIndex(str, idx);

    const auto strLen = str.size();
    if (wordEndIdx >= strLen)
        return strLen;

    if (String::npos == DefaultWhitespace.find(str[wordEndIdx]))
        return wordEndIdx;

    idx = str.find_first_not_of(DefaultWhitespace, wordEndIdx);
    return (String::npos == idx) ? strLen : idx;
}


/*************************************************************************
    Trim all characters from the set specified in \a chars from the
    beginning of 'str'.
*************************************************************************/
void TextUtils::trimLeadingChars(String& str, const String& chars)
{
    String::size_type idx = str.find_first_not_of(chars);

    if (idx != String::npos)
    {
        str.erase(0, idx);
    }
    else
    {
        str.erase();
    }

}


/*************************************************************************
    Trim all characters from the set specified in \a chars from the end
    of 'str'.
*************************************************************************/
void TextUtils::trimTrailingChars(String& str, const String& chars)
{
    const auto idx = str.find_last_not_of(chars);
    if (idx != String::npos)
        str.resize(idx + 1);
    else
        str.erase();
}

//----------------------------------------------------------------------------//
std::u32string TextUtils::toUtf32(const String& str, [[maybe_unused]] std::vector<size_t>* codeUnitIndices)
{
#if CEGUI_STRING_CLASS == CEGUI_STRING_CLASS_UTF_8
    return String::convertUtf8ToUtf32(str.data(), str.size(), codeUnitIndices);
#elif CEGUI_STRING_CLASS == CEGUI_STRING_CLASS_UTF_32
    return str.getString();
#else
    // A negative char would become an invalid code point
    const auto chars = reinterpret_cast<const unsigned char*>(str.data());
    return std::u32string(chars, chars + str.size());
#endif
}

//----------------------------------------------------------------------------//
String TextUtils::fromUtf32(const std::u32string& str)
{
#if CEGUI_STRING_CLASS != CEGUI_STRING_CLASS_ASCII
    return str;
#else
    String result(str.size(), '?');
    std::transform(str.begin(), str.end(), result.begin(),
        [](char32_t codePoint) { return codePoint <= 0xFF ? static_cast<char>(codePoint) : '?'; });
    return result;
#endif
}

}
