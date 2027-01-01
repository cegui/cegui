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
#include "TestContext.h"
#include "CEGUI/SchemeManager.h"
#include "CEGUI/WindowFactoryManager.h"
#include "CEGUI/falagard/WidgetLookManager.h"

#include <boost/test/unit_test.hpp>

#include <algorithm>
#include <sstream>

using namespace CEGUI;

namespace
{
struct SkinsFixture : TestContext
{
    SkinsFixture() : TestContext(Sizef(800.f, 600.f))
    {
        for (const char* name : {"Generic", "VanillaSkin", "WindowsLook"})
        {
            SchemeManager::getSingleton().createFromFile(String(name) + ".scheme");
        }
    }
};

//! The order of the elements in a saved look can change
std::vector<std::string> getSortedLines(const String& text)
{
    std::istringstream stream(text.c_str());
    std::vector<std::string> lines;
    for (std::string line; std::getline(stream, line);)
        lines.push_back(line);
    std::sort(lines.begin(), lines.end());
    return lines;
}
}

BOOST_FIXTURE_TEST_SUITE(Skins, SkinsFixture)

BOOST_AUTO_TEST_CASE(SavedLooksAreTheSame)
{
    WidgetLookManager& looks = WidgetLookManager::getSingleton();
    std::vector<String> names;
    for (const auto& pair : looks.getWidgetLookPointerMap())
        names.push_back(pair.first);
    BOOST_TEST(names.size() > 100u);

    for (const String& name : names)
    {
        BOOST_TEST_CONTEXT(name)
        {
            const String copyName = "SkinsTest/" + name;
            String xml = looks.getWidgetLookAsString(name);
            const size_t pos = xml.find("\"" + name + "\"");
            BOOST_REQUIRE((pos != String::npos));
            xml.replace(pos + 1, name.size(), copyName);

            looks.parseLookNFeelSpecificationFromString(xml);
            BOOST_TEST((getSortedLines(looks.getWidgetLookAsString(copyName)) == getSortedLines(xml)));
            looks.eraseWidgetLook(copyName);
        }
    }
}

BOOST_AUTO_TEST_CASE(WidgetsCanBeDrawnAndSaved)
{
    WindowManager& windows = WindowManager::getSingleton();
    Window* const root = windows.createWindow("DefaultWindow");
    d_context.setRootWindow(root);

    std::vector<String> types;
    for (auto it = WindowFactoryManager::getSingleton().getFalagardMappingIterator(); !it.isAtEnd(); ++it)
        types.push_back(it.getCurrentKey());
    BOOST_TEST(types.size() > 100u);

    for (const String& type : types)
    {
        BOOST_TEST_CONTEXT(type)
        {
            Window* const window = root->createChild(type, "Widget");
            // Popup menus set their own size
            if (!window->isPropertyPresent("AutoResizeEnabled") || window->getProperty("AutoResizeEnabled") != "true")
                window->setSize(USize(cegui_absdim(200.f), cegui_absdim(100.f)));
            window->setText("Some text");
            d_context.draw();
            window->setEnabled(false);
            d_context.draw();

            // The children of a colour picker are not auto windows, so they would be created twice
            if (type.find("ColourPicker") != String::npos)
            {
                windows.destroyWindow(window);
                continue;
            }

            const String xml = windows.getLayoutAsString(*window);
            Window* const copy = windows.loadLayoutFromString(xml);
            BOOST_CHECK_EQUAL(windows.getLayoutAsString(*copy), xml);
            windows.destroyWindow(copy);
            windows.destroyWindow(window);
            windows.cleanDeadPool();
        }
    }
}

BOOST_AUTO_TEST_CASE(DirectionChangesAreDrawn)
{
    Window* const root = WindowManager::getSingleton().createWindow("DefaultWindow");
    d_context.setRootWindow(root);
    const std::pair<const char*, const char*> properties[] = {
        {"TaharezLook/ProgressBar", "VerticalProgress"}, {"TaharezLook/ProgressBar", "ReversedProgress"},
        {"TaharezLook/Slider", "VerticalSlider"}, {"TaharezLook/Slider", "ReversedDirection"},
        {"TaharezLook/VerticalScrollbar", "VerticalScrollbar"}};
    for (const auto& [type, property] : properties)
    {
        BOOST_TEST_CONTEXT(type << " " << property)
        {
            Window* const window = root->createChild(type);
            window->setSize(USize(cegui_absdim(200.f), cegui_absdim(100.f)));
            const Window* const thumb = window->isChild("__auto_thumb__") ? window->getChild("__auto_thumb__") : nullptr;
            d_context.draw();
            BOOST_TEST(!d_context.isDirty());
            const glm::vec2 oldPosition = thumb ? thumb->getPixelPosition() : glm::vec2();

            window->setProperty(property, window->getProperty(property) == "true" ? "false" : "true");
            BOOST_TEST(d_context.isDirty());
            if (String(type) == "TaharezLook/Slider")
            {
                BOOST_REQUIRE(thumb);
                BOOST_TEST((thumb->getPixelPosition() != oldPosition));
            }
        }
    }
}

BOOST_AUTO_TEST_CASE(ValuesThatDifferFromTheStartValueAreSaved)
{
    WindowManager& windows = WindowManager::getSingleton();
    const char* const properties[][3] = {
        {"TaharezLook/PopupMenu", "AutoResizeEnabled", "false"}, {"TaharezLook/PopupMenu", "ItemSpacing", "10"},
        {"TaharezLook/MenuItem", "AutoPopupTimeout", "0"}, {"TaharezLook/ProgressBar", "StepSize", "0"}};
    for (const auto& [type, property, value] : properties)
    {
        BOOST_TEST_CONTEXT(type << " " << property)
        {
            Window* const window = windows.createWindow(type);
            BOOST_TEST(window->isPropertyDefault(property));
            window->setProperty(property, value);
            Window* const copy = windows.loadLayoutFromString(windows.getLayoutAsString(*window));
            BOOST_TEST(copy->getProperty(property) == value);
            windows.destroyWindow(copy);
            windows.destroyWindow(window);
        }
    }
}

BOOST_AUTO_TEST_CASE(ClonedWidgetsAreTheSame)
{
    WindowManager& windows = WindowManager::getSingleton();
    for (auto it = WindowFactoryManager::getSingleton().getFalagardMappingIterator(); !it.isAtEnd(); ++it)
    {
        const String type = it.getCurrentKey();
        // The children of a colour picker are not auto windows, so they would be created twice
        if (type.find("ColourPicker") != String::npos)
            continue;

        BOOST_TEST_CONTEXT(type)
        {
            Window* const window = windows.createWindow(type, "Widget");
            window->setArea(cegui_absdim(1.f), cegui_absdim(2.f), cegui_absdim(200.f), cegui_absdim(100.f));
            window->setText("Some text");
            window->setAlpha(0.5f);
            window->setEnabled(false);
            Window* const copy = window->clone();
            BOOST_CHECK_EQUAL(windows.getLayoutAsString(*copy), windows.getLayoutAsString(*window));
            windows.destroyWindow(copy);
            windows.destroyWindow(window);
            windows.cleanDeadPool();
        }
    }
}

BOOST_AUTO_TEST_CASE(EnabledFramesOfStaticWidgetsAreSaved)
{
    // Use an empty look because the looks of all skins set both properties themselves
    const String type("Test/EmptyStatic");
    if (!WindowFactoryManager::getSingleton().isFalagardMappedType(type))
    {
        WidgetLookManager::getSingleton().parseLookNFeelSpecificationFromString(
            R"(<Falagard version="7"><WidgetLook name="Test/EmptyStatic"></WidgetLook></Falagard>)");
        WindowFactoryManager::getSingleton().addFalagardWindowMapping(type, "DefaultWindow", type, "Core/Static");
    }

    WindowManager& windows = WindowManager::getSingleton();
    Window* const window = windows.createWindow(type);
    for (const char* const property : {"FrameEnabled", "BackgroundEnabled"})
    {
        BOOST_TEST(window->isPropertyDefault(property));
        window->setProperty(property, "true");
        Window* const copy = windows.loadLayoutFromString(windows.getLayoutAsString(*window));
        BOOST_TEST(copy->getProperty(property) == "true");
        windows.destroyWindow(copy);
    }
    windows.destroyWindow(window);
}

BOOST_AUTO_TEST_SUITE_END()
