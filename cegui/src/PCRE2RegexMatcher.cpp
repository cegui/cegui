/***************************************************************************
 *   Copyright (C) 2004 - 2026 Paul D Turner & The CEGUI Development Team
 *   Copyright (C) 2026 Florian Richter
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
#include "CEGUI/PCRE2RegexMatcher.h"
#include "CEGUI/Exceptions.h"
#include "CEGUI/PropertyHelper.h"

#define PCRE2_CODE_UNIT_WIDTH 8
#include <pcre2.h>

namespace CEGUI
{

//----------------------------------------------------------------------------//
static String getErrorText(int errorCode)
{
    PCRE2_UCHAR text[256] = {};
    pcre2_get_error_message(errorCode, text, sizeof(text));
    return String(reinterpret_cast<const char*>(text));
}

//----------------------------------------------------------------------------//
PCRE2RegexMatcher::PCRE2RegexMatcher() : d_regex(nullptr, &pcre2_code_free) {}
PCRE2RegexMatcher::~PCRE2RegexMatcher() = default;

//----------------------------------------------------------------------------//
void PCRE2RegexMatcher::setRegexString(const String& regex)
{
#if CEGUI_STRING_CLASS == CEGUI_STRING_CLASS_UTF_32
    const std::string regexUtf8 = String::convertUtf32ToUtf8(regex.getString());
#else
    const String& regexUtf8 = regex;
#endif

    // The regex has to match the entire string
    const std::unique_ptr<pcre2_compile_context, decltype(&pcre2_compile_context_free)> context(
        pcre2_compile_context_create(nullptr), &pcre2_compile_context_free);
    pcre2_set_compile_extra_options(context.get(), PCRE2_EXTRA_MATCH_LINE);

    int errorCode;
    PCRE2_SIZE errorOffset;
    pcre2_code* newRegex = pcre2_compile(reinterpret_cast<PCRE2_SPTR>(regexUtf8.data()), regexUtf8.size(),
        PCRE2_UTF | PCRE2_UCP | PCRE2_DOLLAR_ENDONLY, &errorCode, &errorOffset, context.get());

    if (!newRegex)
        throw InvalidRequestException(
            "Bad RegEx set: '" + regex + "'.  Additional Information: " + getErrorText(errorCode));

    d_regex.reset(newRegex);
    d_string = regex;
}

//----------------------------------------------------------------------------//
RegexMatchState PCRE2RegexMatcher::getMatchStateOfString(const String& str) const
{
    if (!d_regex)
        throw InvalidRequestException(
            "Attempt to use invalid RegEx '" + d_string + "'.");

#if CEGUI_STRING_CLASS == CEGUI_STRING_CLASS_UTF_32
    const std::string strUtf8 = String::convertUtf32ToUtf8(str.getString());
#else
    const String& strUtf8 = str;
#endif

    const std::unique_ptr<pcre2_match_data, decltype(&pcre2_match_data_free)> matchData(
        pcre2_match_data_create(1, nullptr), &pcre2_match_data_free);
    const int result = pcre2_match(d_regex.get(), reinterpret_cast<PCRE2_SPTR>(strUtf8.data()), strUtf8.size(),
        0, PCRE2_PARTIAL_SOFT, matchData.get(), nullptr);

    if (result >= 0)
        return RegexMatchState::Valid;

    if (result == PCRE2_ERROR_PARTIAL)
        return RegexMatchState::Partial;

    const bool isInvalidUtf8 = result <= PCRE2_ERROR_UTF8_ERR1 && result >= PCRE2_ERROR_UTF8_ERR21;
    if (result == PCRE2_ERROR_NOMATCH || isInvalidUtf8)
        return RegexMatchState::Invalid;

    throw InvalidRequestException(
        "PCRE2 Error: " + getErrorText(result) +
        " occurred while attempting to match the RegEx '" + d_string + "'.");
}

}
