/***********************************************************************
 *    created:    15/11/2012
 *    author:     Martin Preisler
 *************************************************************************/
/***************************************************************************
 *   Copyright (C) 2004 - 2012 Paul D Turner & The CEGUI Development Team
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

#include "CEGUI/Base.h"
#include "CEGUI/Exceptions.h"

#if defined(CEGUI_REGEX_MATCHER_PCRE2) || defined(CEGUI_REGEX_MATCHER_PCRE) || defined(CEGUI_REGEX_MATCHER_STD)

#if defined(CEGUI_REGEX_MATCHER_PCRE2)
#include "CEGUI/PCRE2RegexMatcher.h"
#elif defined(CEGUI_REGEX_MATCHER_PCRE)
#include "CEGUI/PCRERegexMatcher.h"
#else
#include "CEGUI/StdRegexMatcher.h"
#endif

#include <boost/test/data/monomorphic.hpp>
#include <boost/test/data/test_case.hpp>
#include <boost/test/unit_test.hpp>

namespace bdata = boost::unit_test::data;

namespace std
{
ostream& operator<< (ostream& os, const CEGUI::RegexMatchState& value)
{
    return os << static_cast<int>(value);
}
}

#if defined(CEGUI_REGEX_MATCHER_PCRE2)
typedef CEGUI::PCRE2RegexMatcher Matcher;
static const CEGUI::RegexMatchState PartialState = CEGUI::RegexMatchState::Partial;
#elif defined(CEGUI_REGEX_MATCHER_PCRE)
typedef CEGUI::PCRERegexMatcher Matcher;
static const CEGUI::RegexMatchState PartialState = CEGUI::RegexMatchState::Partial;
#else
typedef CEGUI::StdRegexMatcher Matcher;
// std::regex can't detect partial matches
static const CEGUI::RegexMatchState PartialState = CEGUI::RegexMatchState::Invalid;
#endif

struct RegexMatchingFixture
{
    Matcher d_regexMatcher;
};

namespace
{
struct RegexSample
{
    const char* regex;
    const char* text;
    CEGUI::RegexMatchState state;
};

std::ostream& operator <<(std::ostream& stream, const RegexSample& sample)
{
    return stream << "\"" << sample.text << "\" with " << sample.regex;
}

const char* const Ipv4Address = "\\b(25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)\\.(25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)\\.(25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)\\.(25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)\\b";

const RegexSample RegexSamples[] = {
    {".*", "", CEGUI::RegexMatchState::Valid},
    {".*", "a", CEGUI::RegexMatchState::Valid},
    {".*", "aaaaa", CEGUI::RegexMatchState::Valid},
    {".*", "a\nb", CEGUI::RegexMatchState::Invalid},
    {".*aaa", "", CEGUI::RegexMatchState::Invalid},
    {".*aaa", "a", PartialState},
    {".*aaa", "aaa", CEGUI::RegexMatchState::Valid},
    {".*aaa", "aaaaa", CEGUI::RegexMatchState::Valid},
    {".*aaa", "aaaaab", PartialState},
    {".+aaa", "", CEGUI::RegexMatchState::Invalid},
    {".+aaa", "a", PartialState},
    {".+aaa", "aaa", PartialState},
    {".+aaa", "aaaa", CEGUI::RegexMatchState::Valid},
    {".+aaa", "aaaaa", CEGUI::RegexMatchState::Valid},
    {".+aaa", "aaaaab", PartialState},
    {"[a-z]", "a", CEGUI::RegexMatchState::Valid},
    {"[a-z]", "b", CEGUI::RegexMatchState::Valid},
    {"[a-z]", "z", CEGUI::RegexMatchState::Valid},
    {"[a-z]", "za", CEGUI::RegexMatchState::Invalid},
    {"[a-z]", "A", CEGUI::RegexMatchState::Invalid},
    {"(abc)+", "ab", PartialState},
    {"(abc)+", "abc", CEGUI::RegexMatchState::Valid},
    {"(abc)+", "bc", CEGUI::RegexMatchState::Invalid},
    {"(abc){2}", "abc", PartialState},
    {"(abc){2}", "abcabc", CEGUI::RegexMatchState::Valid},
    {"(abc){2}", "bc", CEGUI::RegexMatchState::Invalid},
    {"[0-9]+(\\.[0-9]+)?", "12", CEGUI::RegexMatchState::Valid},
    {"[0-9]+(\\.[0-9]+)?", "12.", PartialState},
    {"[0-9]+(\\.[0-9]+)?", "12.5", CEGUI::RegexMatchState::Valid},
    {"[0-9]+(\\.[0-9]+)?", "12.a", CEGUI::RegexMatchState::Invalid},
    {Ipv4Address, "192.", PartialState},
    {Ipv4Address, "192.168", PartialState},
    {Ipv4Address, "192.168.1", PartialState},
    {Ipv4Address, "192.168.1.", PartialState},
    {Ipv4Address, "192.168.1.1", CEGUI::RegexMatchState::Valid},
    {Ipv4Address, "192.168.1.111", CEGUI::RegexMatchState::Valid},
    {Ipv4Address, "292.168.1.111", CEGUI::RegexMatchState::Invalid},
    {Ipv4Address, "192:168.1.111", CEGUI::RegexMatchState::Invalid},
    {Ipv4Address, "a.168.1.111", CEGUI::RegexMatchState::Invalid},
    {Ipv4Address, "192.168.1.111:", CEGUI::RegexMatchState::Invalid},
    {Ipv4Address, ":192.168.1.111", CEGUI::RegexMatchState::Invalid},
};
}

BOOST_FIXTURE_TEST_SUITE(RegexMatcherTests, RegexMatchingFixture)

BOOST_AUTO_TEST_CASE(RegexStringPersistence)
{
    d_regexMatcher.setRegexString("abc");
    BOOST_TEST(d_regexMatcher.getRegexString() == "abc");

    d_regexMatcher.setRegexString("(abc)");
    BOOST_TEST(d_regexMatcher.getRegexString() == "(abc)");
}

BOOST_AUTO_TEST_CASE(InvalidRegexThrowsAndKeepsTheOldOne)
{
    d_regexMatcher.setRegexString("abc");
    BOOST_CHECK_THROW(d_regexMatcher.setRegexString("(abc"), CEGUI::InvalidRequestException);
    BOOST_TEST(d_regexMatcher.getRegexString() == "abc");
    BOOST_TEST(d_regexMatcher.getMatchStateOfString("abc") == CEGUI::RegexMatchState::Valid);
}

BOOST_DATA_TEST_CASE(MatchState, bdata::make(RegexSamples), sample)
{
    d_regexMatcher.setRegexString(sample.regex);
    BOOST_TEST(d_regexMatcher.getMatchStateOfString(sample.text) == sample.state);
}

#ifdef CEGUI_REGEX_MATCHER_PCRE2
BOOST_AUTO_TEST_CASE(WholeTextIsCompared)
{
    d_regexMatcher.setRegexString("abc$");
    BOOST_TEST(d_regexMatcher.getMatchStateOfString("abc") == CEGUI::RegexMatchState::Valid);
    BOOST_TEST(d_regexMatcher.getMatchStateOfString("abc\n") == CEGUI::RegexMatchState::Invalid);

    d_regexMatcher.setRegexString("a|ab");
    BOOST_TEST(d_regexMatcher.getMatchStateOfString("ab") == CEGUI::RegexMatchState::Valid);
}

BOOST_AUTO_TEST_CASE(OtherLettersAreWordCharacters)
{
    d_regexMatcher.setRegexString("\\w{3}");
    BOOST_TEST(d_regexMatcher.getMatchStateOfString("\xC3\xA4\xC3\xB6\xC3\xBC") == CEGUI::RegexMatchState::Valid);
}
#endif

BOOST_AUTO_TEST_CASE(LongText)
{
    d_regexMatcher.setRegexString(".*");
    BOOST_TEST(d_regexMatcher.getMatchStateOfString(CEGUI::String(1000000, 'a')) == CEGUI::RegexMatchState::Valid);
}

BOOST_AUTO_TEST_SUITE_END()

#endif
