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
#include "CEGUI/Exceptions.h"
#include "CEGUI/Window.h"
#include "CEGUI/WindowFactoryManager.h"
#include "CEGUI/WindowManager.h"
#include "CEGUI/falagard/WidgetLookManager.h"

#include <boost/test/unit_test.hpp>

#include <cstddef>
#include <stdexcept>

using namespace CEGUI;

struct WindowCreationFixture
{
    WindowCreationFixture() : d_windowCount(countWindows())
    {
        // Creates the first child, then fails because the type of the second child is unknown
        WidgetLookManager::getSingleton().parseLookNFeelSpecificationFromString(R"(<Falagard version="7">
            <WidgetLook name="CreationTest/BrokenChild">
                <Child type="DefaultWindow" nameSuffix="__auto_a__">
                    <Area>
                        <Dim type="LeftEdge"><AbsoluteDim value="0" /></Dim>
                        <Dim type="TopEdge"><AbsoluteDim value="0" /></Dim>
                        <Dim type="Width"><AbsoluteDim value="9" /></Dim>
                        <Dim type="Height"><AbsoluteDim value="9" /></Dim>
                    </Area>
                </Child>
                <Child type="CreationTest/UnknownType" nameSuffix="__auto_b__">
                    <Area>
                        <Dim type="LeftEdge"><AbsoluteDim value="0" /></Dim>
                        <Dim type="TopEdge"><AbsoluteDim value="0" /></Dim>
                        <Dim type="Width"><AbsoluteDim value="9" /></Dim>
                        <Dim type="Height"><AbsoluteDim value="9" /></Dim>
                    </Area>
                </Child>
            </WidgetLook>
        </Falagard>)");
    }

    ~WindowCreationFixture()
    {
        WindowFactoryManager::getSingleton().removeFalagardWindowMapping("CreationTest/Window");
        WidgetLookManager::getSingleton().eraseWidgetLook("CreationTest/BrokenChild");
        WindowManager::getSingleton().cleanDeadPool();
    }

    static std::size_t countWindows()
    {
        std::size_t count = 0;
        for (auto it = WindowManager::getSingleton().getIterator(); !it.isAtEnd(); ++it)
            ++count;
        return count;
    }

    void checkCreationFails(const String& look, const String& renderer)
    {
        WindowFactoryManager::getSingleton().addFalagardWindowMapping("CreationTest/Window", "DefaultWindow", look, renderer);
        BOOST_CHECK_THROW(WindowManager::getSingleton().createWindow("CreationTest/Window"), UnknownObjectException);
        BOOST_TEST(countWindows() == d_windowCount);
    }

    const std::size_t d_windowCount;
};

BOOST_FIXTURE_TEST_SUITE(WindowCreationTests, WindowCreationFixture)

BOOST_AUTO_TEST_CASE(BrokenChildLeavesNoWindows)
{
    checkCreationFails("CreationTest/BrokenChild", "Core/Default");
}

BOOST_AUTO_TEST_CASE(UnknownLookThrows)
{
    checkCreationFails("CreationTest/UnknownLook", "Core/Default");
}

BOOST_AUTO_TEST_CASE(UnknownRendererThrows)
{
    checkCreationFails("TaharezLook/Label", "CreationTest/UnknownRenderer");
}

BOOST_AUTO_TEST_CASE(BrokenLayoutLeavesNoWindows)
{
    const auto callback = [](Window*, String& name, String&, void*) -> bool
    {
        if (name == "Alpha")
            throw std::runtime_error("The application rejects this property.");
        return true;
    };
    BOOST_CHECK_THROW(WindowManager::getSingleton().loadLayoutFromString(R"(<GUILayout version="4">
        <Window type="DefaultWindow" name="CreationTest">
            <Window type="DefaultWindow" name="First" />
            <Window type="DefaultWindow" name="Second"><Property name="Alpha" value="1" /></Window>
        </Window>
    </GUILayout>)", callback), std::runtime_error);
    BOOST_TEST(countWindows() == d_windowCount);
}

BOOST_AUTO_TEST_SUITE_END()
