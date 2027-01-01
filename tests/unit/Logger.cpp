/***************************************************************************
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
#include "CEGUI/Logger.h"
#include "CEGUI/Window.h"
#include "CEGUI/WindowManager.h"

#include <boost/test/unit_test.hpp>

#include <cstdio>
#include <fstream>
#include <iterator>
#include <sstream>
#include <string>

using namespace CEGUI;

struct LoggerFixture
{
    LoggerFixture() { d_logger.setLogFilename("LoggerTests.log"); }

    ~LoggerFixture()
    {
        d_logger.setLoggingLevel(d_level);
        d_logger.setLogFilename("CEGUI.log", true);
        std::remove("LoggerTests.log");
    }

    static bool isLogged(const String& text)
    {
        std::ifstream file("LoggerTests.log");
        const std::string content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
        return String(content.c_str()).find(text) != String::npos;
    }

    Logger& d_logger = Logger::getSingleton();
    const LoggingLevel d_level = d_logger.getLoggingLevel();
};

BOOST_FIXTURE_TEST_SUITE(LoggerTests, LoggerFixture)

BOOST_AUTO_TEST_CASE(LevelFiltersMessages)
{
    d_logger.setLoggingLevel(LoggingLevel::Warning);
    d_logger.logEvent("An error", LoggingLevel::Error);
    d_logger.logEvent("A warning", LoggingLevel::Warning);
    d_logger.logEvent("A detail", LoggingLevel::Informative);
    BOOST_TEST(isLogged("(Error)\tAn error"));
    BOOST_TEST(isLogged("(Warn)\tA warning"));
    BOOST_TEST(!isLogged("A detail"));

    d_logger.setLoggingLevel(LoggingLevel::Informative);
    d_logger.logEvent("Another detail", LoggingLevel::Informative);
    BOOST_TEST(isLogged("(Info) \tAnother detail"));
}

BOOST_AUTO_TEST_CASE(DestroyedWindowIsLoggedWithItsAddress)
{
    d_logger.setLoggingLevel(LoggingLevel::Informative);
    Window* const window = WindowManager::getSingleton().createWindow("DefaultWindow", "LoggedWindow");
    std::ostringstream address;
    address << static_cast<const void*>(window);
    WindowManager::getSingleton().destroyWindow(window);
    BOOST_TEST(isLogged(("Window at 'LoggedWindow' will be added to dead pool. " + address.str()).c_str()));
}

BOOST_AUTO_TEST_SUITE_END()
