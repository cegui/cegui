/***********************************************************************
 *    created:    15/11/2012
 *    author:     Martin Preisler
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

#include "CEGUI/Base.h"
#include "CEGUI/Exceptions.h"

#if defined(CEGUI_REGEX_MATCHER_PCRE) || defined(CEGUI_REGEX_MATCHER_STD)

#ifdef CEGUI_REGEX_MATCHER_PCRE
#include "CEGUI/PCRERegexMatcher.h"
#else
#include "CEGUI/StdRegexMatcher.h"
#endif

#include <boost/test/unit_test.hpp>

namespace std
{
ostream& operator<< (ostream& os, const CEGUI::RegexMatchState& value)
{
    return os << static_cast<int>(value);
}
}

#ifdef CEGUI_REGEX_MATCHER_PCRE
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

BOOST_FIXTURE_TEST_SUITE(RegexMatching, RegexMatchingFixture)

BOOST_AUTO_TEST_CASE(RegexStringPersistence)
{
    d_regexMatcher.setRegexString("abc");
    BOOST_CHECK_EQUAL(d_regexMatcher.getRegexString(), "abc");

    d_regexMatcher.setRegexString("(abc)");
    BOOST_CHECK_EQUAL(d_regexMatcher.getRegexString(), "(abc)");
}

BOOST_AUTO_TEST_CASE(InvalidRegexThrowsAndKeepsTheOldOne)
{
    d_regexMatcher.setRegexString("abc");
    BOOST_CHECK_THROW(d_regexMatcher.setRegexString("(abc"), CEGUI::InvalidRequestException);
    BOOST_CHECK_EQUAL(d_regexMatcher.getRegexString(), "abc");
    BOOST_CHECK_EQUAL(d_regexMatcher.getMatchStateOfString("abc"), CEGUI::RegexMatchState::Valid);
}

BOOST_AUTO_TEST_CASE(Trivial)
{
    d_regexMatcher.setRegexString(".*");
    BOOST_CHECK_EQUAL(d_regexMatcher.getMatchStateOfString(""), CEGUI::RegexMatchState::Valid);
    BOOST_CHECK_EQUAL(d_regexMatcher.getMatchStateOfString("a"), CEGUI::RegexMatchState::Valid);
    BOOST_CHECK_EQUAL(d_regexMatcher.getMatchStateOfString("aaaaa"), CEGUI::RegexMatchState::Valid);
    BOOST_CHECK_EQUAL(d_regexMatcher.getMatchStateOfString(CEGUI::String(1000000, 'a')), CEGUI::RegexMatchState::Valid);
    BOOST_CHECK_EQUAL(d_regexMatcher.getMatchStateOfString("a\nb"), CEGUI::RegexMatchState::Invalid);
}

BOOST_AUTO_TEST_CASE(Partial)
{
    d_regexMatcher.setRegexString(".*aaa");
    BOOST_CHECK_EQUAL(d_regexMatcher.getMatchStateOfString(""), CEGUI::RegexMatchState::Invalid);
    BOOST_CHECK_EQUAL(d_regexMatcher.getMatchStateOfString("a"), PartialState);
    BOOST_CHECK_EQUAL(d_regexMatcher.getMatchStateOfString("aaa"), CEGUI::RegexMatchState::Valid);
    BOOST_CHECK_EQUAL(d_regexMatcher.getMatchStateOfString("aaaaa"), CEGUI::RegexMatchState::Valid);
    BOOST_CHECK_EQUAL(d_regexMatcher.getMatchStateOfString("aaaaab"), PartialState);

    d_regexMatcher.setRegexString(".+aaa");
    BOOST_CHECK_EQUAL(d_regexMatcher.getMatchStateOfString(""), CEGUI::RegexMatchState::Invalid);
    BOOST_CHECK_EQUAL(d_regexMatcher.getMatchStateOfString("a"), PartialState);
    BOOST_CHECK_EQUAL(d_regexMatcher.getMatchStateOfString("aaa"), PartialState);
    BOOST_CHECK_EQUAL(d_regexMatcher.getMatchStateOfString("aaaa"), CEGUI::RegexMatchState::Valid);
    BOOST_CHECK_EQUAL(d_regexMatcher.getMatchStateOfString("aaaaa"), CEGUI::RegexMatchState::Valid);
    BOOST_CHECK_EQUAL(d_regexMatcher.getMatchStateOfString("aaaaab"), PartialState);
}

BOOST_AUTO_TEST_CASE(CharacterGroups)
{
    d_regexMatcher.setRegexString("[a-z]");
    BOOST_CHECK_EQUAL(d_regexMatcher.getMatchStateOfString("a"), CEGUI::RegexMatchState::Valid);
    BOOST_CHECK_EQUAL(d_regexMatcher.getMatchStateOfString("b"), CEGUI::RegexMatchState::Valid);
    BOOST_CHECK_EQUAL(d_regexMatcher.getMatchStateOfString("z"), CEGUI::RegexMatchState::Valid);
    BOOST_CHECK_EQUAL(d_regexMatcher.getMatchStateOfString("za"), CEGUI::RegexMatchState::Invalid);
    BOOST_CHECK_EQUAL(d_regexMatcher.getMatchStateOfString("A"), CEGUI::RegexMatchState::Invalid);
}

BOOST_AUTO_TEST_CASE(RepeatedSeqs)
{
    d_regexMatcher.setRegexString("(abc)+");
    BOOST_CHECK_EQUAL(d_regexMatcher.getMatchStateOfString("ab"), PartialState);
    BOOST_CHECK_EQUAL(d_regexMatcher.getMatchStateOfString("abc"), CEGUI::RegexMatchState::Valid);
    BOOST_CHECK_EQUAL(d_regexMatcher.getMatchStateOfString("bc"), CEGUI::RegexMatchState::Invalid);

    d_regexMatcher.setRegexString("(abc){2}");
    BOOST_CHECK_EQUAL(d_regexMatcher.getMatchStateOfString("abc"), PartialState);
    BOOST_CHECK_EQUAL(d_regexMatcher.getMatchStateOfString("abcabc"), CEGUI::RegexMatchState::Valid);
    BOOST_CHECK_EQUAL(d_regexMatcher.getMatchStateOfString("bc"), CEGUI::RegexMatchState::Invalid);
}

BOOST_AUTO_TEST_CASE(SmokeTests)
{
    // IPv4 address
    d_regexMatcher.setRegexString("\\b(25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)\\.(25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)\\.(25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)\\.(25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)\\b");
    BOOST_CHECK_EQUAL(d_regexMatcher.getMatchStateOfString("192."), PartialState);
    BOOST_CHECK_EQUAL(d_regexMatcher.getMatchStateOfString("192.168"), PartialState);
    BOOST_CHECK_EQUAL(d_regexMatcher.getMatchStateOfString("192.168.1"), PartialState);
    BOOST_CHECK_EQUAL(d_regexMatcher.getMatchStateOfString("192.168.1."), PartialState);
    BOOST_CHECK_EQUAL(d_regexMatcher.getMatchStateOfString("192.168.1.1"), CEGUI::RegexMatchState::Valid);
    BOOST_CHECK_EQUAL(d_regexMatcher.getMatchStateOfString("192.168.1.111"), CEGUI::RegexMatchState::Valid);
    BOOST_CHECK_EQUAL(d_regexMatcher.getMatchStateOfString("292.168.1.111"), CEGUI::RegexMatchState::Invalid);
    BOOST_CHECK_EQUAL(d_regexMatcher.getMatchStateOfString("192:168.1.111"), CEGUI::RegexMatchState::Invalid);
    BOOST_CHECK_EQUAL(d_regexMatcher.getMatchStateOfString("a.168.1.111"), CEGUI::RegexMatchState::Invalid);
    BOOST_CHECK_EQUAL(d_regexMatcher.getMatchStateOfString("192.168.1.111:"), CEGUI::RegexMatchState::Invalid);
    BOOST_CHECK_EQUAL(d_regexMatcher.getMatchStateOfString(":192.168.1.111"), CEGUI::RegexMatchState::Invalid);
}

BOOST_AUTO_TEST_SUITE_END()

#endif
