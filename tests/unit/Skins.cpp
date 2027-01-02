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
#include "CEGUI/widgets/ItemListBase.h"

#include <boost/test/data/monomorphic.hpp>
#include <boost/test/data/test_case.hpp>
#include <boost/test/unit_test.hpp>

#include <algorithm>

using namespace CEGUI;
namespace bdata = boost::unit_test::data;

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
std::vector<String> getSortedLines(const String& text)
{
    std::vector<String> lines;
    for (size_t start = 0; start < text.size();)
    {
        const size_t end = std::min(text.find('\n', start), text.size());
        lines.push_back(text.substr(start, end - start));
        start = end + 1;
    }
    std::sort(lines.begin(), lines.end());
    return lines;
}
}

namespace
{
struct PropertySample
{
    const char* type;
    const char* property;
    const char* value; //!< Can be nullptr
};

std::ostream& operator <<(std::ostream& stream, const PropertySample& sample)
{
    return stream << sample.type << " " << sample.property;
}

const PropertySample DirectionSamples[] = {
    {"TaharezLook/ProgressBar", "VerticalProgress", nullptr}, {"TaharezLook/ProgressBar", "ReversedProgress", nullptr},
    {"TaharezLook/Slider", "VerticalSlider", nullptr}, {"TaharezLook/Slider", "ReversedDirection", nullptr},
    {"TaharezLook/VerticalScrollbar", "VerticalScrollbar", nullptr}};

const PropertySample ChangedValueSamples[] = {
    {"TaharezLook/PopupMenu", "AutoResizeEnabled", "false"}, {"TaharezLook/PopupMenu", "ItemSpacing", "10"},
    {"TaharezLook/MenuItem", "AutoPopupTimeout", "0"}, {"TaharezLook/ProgressBar", "StepSize", "0"}};
}

BOOST_FIXTURE_TEST_SUITE(SkinTests, SkinsFixture)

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
            BOOST_TEST_REQUIRE((pos != String::npos));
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
            BOOST_TEST(windows.getLayoutAsString(*copy) == xml);
            windows.destroyWindow(copy);
            windows.destroyWindow(window);
            windows.cleanDeadPool();
        }
    }
}

BOOST_DATA_TEST_CASE(DirectionChangesAreDrawn, bdata::make(DirectionSamples), sample)
{
    Window* const root = WindowManager::getSingleton().createWindow("DefaultWindow");
    d_context.setRootWindow(root);
    Window* const window = root->createChild(sample.type);
    window->setSize(USize(cegui_absdim(200.f), cegui_absdim(100.f)));
    const Window* const thumb = window->isChild("__auto_thumb__") ? window->getChild("__auto_thumb__") : nullptr;
    d_context.draw();
    BOOST_TEST(!d_context.isDirty());
    const glm::vec2 oldPosition = thumb ? thumb->getPixelPosition() : glm::vec2();

    window->setProperty(sample.property, window->getProperty(sample.property) == "true" ? "false" : "true");
    BOOST_TEST(d_context.isDirty());
    if (String(sample.type) == "TaharezLook/Slider")
    {
        BOOST_TEST_REQUIRE(thumb);
        BOOST_TEST((thumb->getPixelPosition() != oldPosition));
    }
}

BOOST_DATA_TEST_CASE(ValuesThatDifferFromTheStartValueAreSaved, bdata::make(ChangedValueSamples), sample)
{
    WindowManager& windows = WindowManager::getSingleton();
    Window* const window = windows.createWindow(sample.type);
    BOOST_TEST(window->isPropertyDefault(sample.property));
    window->setProperty(sample.property, sample.value);
    Window* const copy = windows.loadLayoutFromString(windows.getLayoutAsString(*window));
    BOOST_TEST(copy->getProperty(sample.property) == sample.value);
    windows.destroyWindow(copy);
    windows.destroyWindow(window);
}

// A new window can have another area because of its look or type
BOOST_DATA_TEST_CASE(EmptyAreaIsSaved, bdata::make({"Generic/Image", "WindowsLook/Button", "DefaultWindow"}), type)
{
    WindowManager& windows = WindowManager::getSingleton();
    Window* const window = windows.createWindow(type);
    window->setArea(URect());
    Window* const copy = windows.loadLayoutFromString(windows.getLayoutAsString(*window));
    BOOST_TEST((copy->getArea() == URect()));
    windows.destroyWindow(copy);
    windows.destroyWindow(window);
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
            // Size the list to its content first because the copy would do that too
            if (const auto list = dynamic_cast<ItemListBase*>(window))
                if (list->isAutoResizeEnabled())
                    list->sizeToContent();
            Window* const copy = window->clone();
            BOOST_TEST(windows.getLayoutAsString(*copy) == windows.getLayoutAsString(*window));
            windows.destroyWindow(copy);
            windows.destroyWindow(window);
            windows.cleanDeadPool();
        }
    }
}

BOOST_DATA_TEST_CASE(EnabledFramesOfStaticWidgetsAreSaved, bdata::make({"FrameEnabled", "BackgroundEnabled"}), property)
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
    BOOST_TEST(window->isPropertyDefault(property));
    window->setProperty(property, "true");
    Window* const copy = windows.loadLayoutFromString(windows.getLayoutAsString(*window));
    BOOST_TEST(copy->getProperty(property) == "true");
    windows.destroyWindow(copy);
    windows.destroyWindow(window);
}

BOOST_AUTO_TEST_SUITE_END()
