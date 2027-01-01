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
#ifndef _CEGUIPCRE2RegexMatcher_h_
#define _CEGUIPCRE2RegexMatcher_h_

#include "CEGUI/RegexMatcher.h"
#include "CEGUI/String.h"
#include <memory>

#if defined(_MSC_VER)
#   pragma warning(push)
#   pragma warning(disable : 4251)
#endif

struct pcre2_real_code_8;

namespace CEGUI
{
/*!
\brief
    Implementation of RegexMatcher using PCRE2.

    The pattern syntax is described at
    https://pcre2project.github.io/pcre2/doc/pcre2pattern/
*/
class CEGUIEXPORT PCRE2RegexMatcher : public RegexMatcher
{
public:

    PCRE2RegexMatcher();
    PCRE2RegexMatcher(const PCRE2RegexMatcher&) = delete;
    PCRE2RegexMatcher& operator=(const PCRE2RegexMatcher&) = delete;
    ~PCRE2RegexMatcher() override;

    void setRegexString(const String& regex) override;
    const String& getRegexString() const override { return d_string; }
    RegexMatchState getMatchStateOfString(const String& str) const override;

private:

    //! Compiled regex, nullptr until a regex is set
    std::unique_ptr<pcre2_real_code_8, void (*)(pcre2_real_code_8*)> d_regex;
    String d_string;
};

}

#if defined(_MSC_VER)
#   pragma warning(pop)
#endif

#endif
