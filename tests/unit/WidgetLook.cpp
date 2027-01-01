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
#include "CEGUI/XMLSerializer.h"
#include "CEGUI/falagard/ImageryComponent.h"
#include "CEGUI/AnimationManager.h"
#include "CEGUI/falagard/WidgetLookFeel.h"
#include "CEGUI/WindowFactoryManager.h"
#include "CEGUI/falagard/WidgetLookManager.h"

#include "CEGUI/falagard/NamedDefinitionCollator.h"

#include <boost/test/unit_test.hpp>

#include <vector>

using namespace CEGUI;

static String createLook(const String& attributes, const std::vector<String>& childNames)
{
    String xml = "<Falagard version=\"7\"><WidgetLook " + attributes + ">";
    for (const String& name : childNames)
        xml += "<Child type=\"DefaultWindow\" nameSuffix=\"" + name + "\"><Area>"
            "<Dim type=\"LeftEdge\"><AbsoluteDim value=\"0\" /></Dim>"
            "<Dim type=\"TopEdge\"><AbsoluteDim value=\"0\" /></Dim>"
            "<Dim type=\"Width\"><AbsoluteDim value=\"9\" /></Dim>"
            "<Dim type=\"Height\"><AbsoluteDim value=\"9\" /></Dim>"
            "</Area></Child>";
    return xml + "</WidgetLook></Falagard>";
}

struct LookChildOrderFixture
{
    LookChildOrderFixture()
    {
        WidgetLookManager& looks = WidgetLookManager::getSingleton();
        looks.parseLookNFeelSpecificationFromString(createLook("name=\"OrderTest/Base\"", d_baseNames));
        looks.parseLookNFeelSpecificationFromString(createLook("name=\"OrderTest/Derived\" inherits=\"OrderTest/Base\"", { "seven", "two", "six" }));
    }

    ~LookChildOrderFixture()
    {
        WindowFactoryManager::getSingleton().removeFalagardWindowMapping("OrderTest/Window");
        WidgetLookManager::getSingleton().eraseWidgetLook("OrderTest/Derived");
        WidgetLookManager::getSingleton().eraseWidgetLook("OrderTest/Base");
    }

    static void checkChildren(const String& look, const std::vector<String>& expectedNames)
    {
        WindowFactoryManager::getSingleton().addFalagardWindowMapping("OrderTest/Window", "DefaultWindow", look, "Core/Default");
        Window* const window = WindowManager::getSingleton().createWindow("OrderTest/Window");
        BOOST_TEST_REQUIRE(window->getChildCount() == expectedNames.size());
        for (size_t i = 0; i < expectedNames.size(); ++i)
            BOOST_TEST(window->getChildAtIndex(i)->getName() == expectedNames[i]);
        WindowManager::getSingleton().destroyWindow(window);
    }

    const std::vector<String> d_baseNames = { "one", "two", "three", "four", "five" };
};

BOOST_FIXTURE_TEST_SUITE(WidgetLookTests, LookChildOrderFixture)

BOOST_AUTO_TEST_CASE(ChildrenHaveDefinitionOrder)
{
    checkChildren("OrderTest/Base", d_baseNames);
}

BOOST_AUTO_TEST_CASE(InheritedChildrenComeFirst)
{
    // OrderTest/Derived has its own "two"
    checkChildren("OrderTest/Derived", { "one", "three", "four", "five", "seven", "two", "six" });
}

BOOST_AUTO_TEST_CASE(ReplacedChildMovesToEnd)
{
    WidgetLookFeel& look = *WidgetLookManager::getSingleton().getWidgetLookPointerMap().at("OrderTest/Base");
    look.addWidgetComponent(WidgetComponent("DefaultWindow", "two", "", true));
    checkChildren("OrderTest/Base", { "one", "three", "four", "five", "two" });
}

BOOST_AUTO_TEST_CASE(OwnChildCanBeAddedAgain)
{
    WidgetLookFeel& look = *WidgetLookManager::getSingleton().getWidgetLookPointerMap().at("OrderTest/Base");
    look.addWidgetComponent(look.getWidgetComponent("two"));
    checkChildren("OrderTest/Base", { "one", "three", "four", "five", "two" });
}

BOOST_AUTO_TEST_CASE(ReferencesToChildrenStayValid)
{
    WidgetLookFeel& look = *WidgetLookManager::getSingleton().getWidgetLookPointerMap().at("OrderTest/Base");
    const WidgetComponent& three = look.getWidgetComponent("three");
    look.addWidgetComponent(WidgetComponent("DefaultWindow", "two", "", true));
    look.addWidgetComponent(WidgetComponent("DefaultWindow", "new", "", true));
    BOOST_TEST(&look.getWidgetComponent("three") == &three);
    BOOST_TEST(three.getWidgetName() == "three");
}

BOOST_AUTO_TEST_CASE(RenamedChildIsFound)
{
    WidgetLookFeel& look = *WidgetLookManager::getSingleton().getWidgetLookPointerMap().at("OrderTest/Base");
    look.getWidgetComponentMap().at("two")->setWidgetName("new");
    BOOST_TEST(look.isWidgetComponentPresent("new"));
    BOOST_TEST(!look.isWidgetComponentPresent("two"));
    checkChildren("OrderTest/Base", { "one", "new", "three", "four", "five" });
}

BOOST_AUTO_TEST_CASE(LastChildIsOnTop)
{
    TestContext context(Sizef(100.f, 100.f));
    WindowFactoryManager::getSingleton().addFalagardWindowMapping("OrderTest/Window", "DefaultWindow", "OrderTest/Base", "Core/Default");
    Window* const window = WindowManager::getSingleton().createWindow("OrderTest/Window");
    context.d_context.setRootWindow(window);

    // All children have the same area
    const Window* const topChild = window->getChildAtPosition(glm::vec2(5.f, 5.f));
    BOOST_TEST_REQUIRE(topChild);
    BOOST_TEST(topChild->getName() == "five");
}

BOOST_AUTO_TEST_CASE(SavedLookKeepsOrder)
{
    const String xml = WidgetLookManager::getSingleton().getWidgetLookAsString("OrderTest/Base");
    size_t pos = 0;
    for (const String& name : d_baseNames)
    {
        pos = xml.find("\"" + name + "\"", pos);
        BOOST_TEST_REQUIRE((pos != String::npos));
    }
}

BOOST_AUTO_TEST_CASE(MapsContainInheritedElements)
{
    WidgetLookManager& looks = WidgetLookManager::getSingleton();
    looks.parseLookNFeelSpecificationFromString(R"(<Falagard version="7">
        <WidgetLook name="MapTest/Base">
            <PropertyDefinition name="Defined" initialValue="1" type="float" />
            <PropertyLinkDefinition name="Linked" targetProperty="Text" />
            <Property name="Alpha" value="0.5" />
            <NamedArea name="Area"><Area>
                <Dim type="LeftEdge"><AbsoluteDim value="0" /></Dim>
                <Dim type="TopEdge"><AbsoluteDim value="0" /></Dim>
                <Dim type="Width"><AbsoluteDim value="9" /></Dim>
                <Dim type="Height"><AbsoluteDim value="9" /></Dim>
            </Area></NamedArea>
            <ImagerySection name="Section" />
            <StateImagery name="Enabled" />
        </WidgetLook>
        <WidgetLook name="MapTest/Derived" inherits="MapTest/Base">
            <ImagerySection name="Section" />
            <ImagerySection name="Other" />
        </WidgetLook>
    </Falagard>)");
    WidgetLookFeel& derived = *looks.getWidgetLookPointerMap().at("MapTest/Derived");

    const auto sections = derived.getImagerySectionMap(true);
    BOOST_TEST(sections.size() == 2u);
    BOOST_TEST(sections.at("Section") == &derived.getImagerySection("Section", false));
    BOOST_TEST(derived.getImagerySectionMap(false).size() == 2u);
    BOOST_TEST(derived.getNamedAreaMap(true).size() == 1u);
    BOOST_TEST(derived.getNamedAreaMap(false).empty());
    BOOST_TEST(derived.getStateImageryMap(true).size() == 1u);
    BOOST_TEST(derived.getPropertyInitialiserMap(true).size() == 1u);
    BOOST_TEST(derived.getPropertyDefinitionMap(true).size() == 1u);
    BOOST_TEST(derived.getPropertyLinkDefinitionMap(true).size() == 1u);

    looks.eraseWidgetLook("MapTest/Derived");
    looks.eraseWidgetLook("MapTest/Base");
}

BOOST_AUTO_TEST_CASE(AnimationOfLookDestroyedBeforeWindow)
{
    WidgetLookManager& looks = WidgetLookManager::getSingleton();
    looks.parseLookNFeelSpecificationFromString(R"(<Falagard version="7">
        <WidgetLook name="OrderTest/Animated">
            <AnimationDefinition name="Fade" duration="1" replayMode="loop">
                <Affector property="Alpha" interpolator="float">
                    <KeyFrame position="0" value="0" />
                    <KeyFrame position="1" value="1" />
                </Affector>
                <Subscription event="Shown" action="Start" />
            </AnimationDefinition>
        </WidgetLook>
    </Falagard>)");
    WindowFactoryManager::getSingleton().addFalagardWindowMapping("OrderTest/Window", "DefaultWindow", "OrderTest/Animated", "Core/Default");
    Window* const window = WindowManager::getSingleton().createWindow("OrderTest/Window");
    AnimationManager& animations = AnimationManager::getSingleton();
    BOOST_TEST_REQUIRE(animations.isAnimationPresent("OrderTest/Animated/Fade"));
    animations.destroyAllInstancesOfAnimation(animations.getAnimation("OrderTest/Animated/Fade"));
    WindowManager::getSingleton().destroyWindow(window);
    WindowManager::getSingleton().cleanDeadPool();
    looks.eraseWidgetLook("OrderTest/Animated");
}

BOOST_AUTO_TEST_CASE(SavedLookKeepsEventLinksAndAnimations)
{
    WidgetLookManager& looks = WidgetLookManager::getSingleton();
    looks.parseLookNFeelSpecificationFromString(R"(<Falagard version="7">
        <WidgetLook name="SaveTest/First">
            <EventLinkDefinition name="Linked">
                <EventLinkTarget widget="__auto_button__" event="Clicked" />
                <EventLinkTarget widget="__auto_other__" />
            </EventLinkDefinition>
            <AnimationDefinition name="Fade" duration="1" replayMode="loop">
                <Affector property="Alpha" interpolator="float">
                    <KeyFrame position="0" value="0" />
                    <KeyFrame position="1" value="1" />
                </Affector>
                <Subscription event="Shown" action="Start" />
            </AnimationDefinition>
        </WidgetLook>
    </Falagard>)");

    const auto rename = [](String xml)
    {
        const String oldName("SaveTest/First");
        const size_t pos = xml.find(oldName);
        BOOST_TEST_REQUIRE((pos != String::npos));
        return xml.replace(pos, oldName.size(), "SaveTest/Second");
    };
    const String saved = looks.getWidgetLookAsString("SaveTest/First");
    BOOST_TEST((saved.find("__auto_other__") != String::npos));
    BOOST_TEST((saved.find("KeyFrame") != String::npos));

    // The loaded copy is the same
    looks.parseLookNFeelSpecificationFromString(rename(saved));
    BOOST_TEST(AnimationManager::getSingleton().isAnimationPresent("SaveTest/Second/Fade"));
    BOOST_TEST(looks.getWidgetLookAsString("SaveTest/Second") == rename(saved));

    looks.eraseWidgetLook("SaveTest/First");
    looks.eraseWidgetLook("SaveTest/Second");
}

BOOST_AUTO_TEST_CASE(LookWithTheSameNameReplacesTheOldOne)
{
    WidgetLookManager& looks = WidgetLookManager::getSingleton();
    looks.parseLookNFeelSpecificationFromString(createLook("name=\"ReplaceTest\"", { "old" }));
    looks.parseLookNFeelSpecificationFromString(createLook("name=\"ReplaceTest\"", { "new" }));
    BOOST_TEST(looks.getWidgetLook("ReplaceTest").isWidgetComponentPresent("new"));
    BOOST_TEST(!looks.getWidgetLook("ReplaceTest").isWidgetComponentPresent("old"));
    looks.eraseWidgetLook("ReplaceTest");
}

BOOST_AUTO_TEST_CASE(EventActionsOfOtherWindowsStayConnected)
{
    WidgetLookManager& looks = WidgetLookManager::getSingleton();
    String xml = createLook("name=\"ActionTest\"", { "child" });
    const String childEnd("</Child>");
    xml.insert(xml.find(childEnd), "<EventAction event=\"TextChanged\" action=\"Redraw\" />");
    looks.parseLookNFeelSpecificationFromString(xml);
    WindowFactoryManager::getSingleton().addFalagardWindowMapping("ActionTest/Window", "DefaultWindow", "ActionTest", "Core/Default");

    WindowManager& windows = WindowManager::getSingleton();
    Window* const first = windows.createWindow("ActionTest/Window");
    Window* const second = windows.createWindow("ActionTest/Window");
    int redraws = 0;
    first->subscribeEvent(Window::EventInvalidated, [&redraws]() { ++redraws; });

    first->getChild("child")->setText("a");
    BOOST_TEST(redraws == 1);
    windows.destroyWindow(second);
    first->getChild("child")->setText("b");
    BOOST_TEST(redraws == 2);

    windows.destroyWindow(first);
    windows.cleanDeadPool();
    WindowFactoryManager::getSingleton().removeFalagardWindowMapping("ActionTest/Window");
    looks.eraseWidgetLook("ActionTest");
}

BOOST_AUTO_TEST_CASE(PropertiesAreSetInDefinitionOrder)
{
    // The slider limits its current value to the maximum value that is set at this time
    WidgetLookManager& looks = WidgetLookManager::getSingleton();
    looks.parseLookNFeelSpecificationFromString("<Falagard version=\"7\"><WidgetLook name=\"PropertyOrderTest\" inherits=\"TaharezLook/Slider\">"
        "<Property name=\"MaximumValue\" value=\"100\" /><Property name=\"CurrentValue\" value=\"50\" />"
        "</WidgetLook></Falagard>");
    WindowFactoryManager::getSingleton().addFalagardWindowMapping("PropertyOrderTest/Slider", "CEGUI/Slider", "PropertyOrderTest", "Core/Slider");
    Window* const slider = WindowManager::getSingleton().createWindow("PropertyOrderTest/Slider");
    BOOST_TEST(slider->getProperty("CurrentValue") == "50");

    WindowManager::getSingleton().destroyWindow(slider);
    WindowManager::getSingleton().cleanDeadPool();
    WindowFactoryManager::getSingleton().removeFalagardWindowMapping("PropertyOrderTest/Slider");
    looks.eraseWidgetLook("PropertyOrderTest");
}

BOOST_AUTO_TEST_CASE(DefinitionIteratorReturnsTheOldPosition)
{
    CEGUI::NamedDefinitionCollator<CEGUI::String, int> values;
    values.set("first", 1);
    values.set("second", 2);

    auto it = values.begin();
    BOOST_TEST(*it++ == 1);
    BOOST_TEST(*it-- == 2);
    BOOST_TEST(*it == 1);
}

BOOST_AUTO_TEST_CASE(LookWithItselfAsChildIsRejected)
{
    WidgetLookManager::getSingleton().parseLookNFeelSpecificationFromString(
        "<Falagard version=\"7\"><WidgetLook name=\"SelfTest/Look\">"
        "<Child type=\"SelfTest/Window\" nameSuffix=\"child\"><Area>"
        "<Dim type=\"LeftEdge\"><AbsoluteDim value=\"0\" /></Dim>"
        "<Dim type=\"TopEdge\"><AbsoluteDim value=\"0\" /></Dim>"
        "<Dim type=\"Width\"><AbsoluteDim value=\"9\" /></Dim>"
        "<Dim type=\"Height\"><AbsoluteDim value=\"9\" /></Dim>"
        "</Area></Child></WidgetLook></Falagard>");
    WindowFactoryManager::getSingleton().addFalagardWindowMapping("SelfTest/Window", "DefaultWindow", "SelfTest/Look", "Core/Default");
    for (int i = 0; i < 2; ++i)
        BOOST_CHECK_THROW(WindowManager::getSingleton().createWindow("SelfTest/Window"), InvalidRequestException);
    WindowManager::getSingleton().cleanDeadPool();
    WindowFactoryManager::getSingleton().removeFalagardWindowMapping("SelfTest/Window");
    WidgetLookManager::getSingleton().eraseWidgetLook("SelfTest/Look");
}

BOOST_AUTO_TEST_CASE(SectionOutsideOfALayerIsRejected)
{
    BOOST_CHECK_THROW(WidgetLookManager::getSingleton().parseLookNFeelSpecificationFromString(
        "<Falagard version=\"7\"><WidgetLook name=\"OrderTest/Invalid\"><StateImagery name=\"Enabled\">"
        "<Section section=\"main\" /></StateImagery></WidgetLook></Falagard>"), Exception);
    BOOST_TEST(!WidgetLookManager::getSingleton().isWidgetLookAvailable("OrderTest/Invalid"));
}

BOOST_AUTO_TEST_CASE(ImageryWithUnknownImageCanBeSaved)
{
    ImageryComponent component;
    component.setImage("OrderTest/Unknown");
    std::ostringstream stream;
    XMLSerializer xml(stream);
    component.writeXMLToStream(xml);
    BOOST_TEST(stream.str().find("</ImageryComponent>") != std::string::npos);
    BOOST_TEST(stream.str().find("<Image ") == std::string::npos);
}

BOOST_AUTO_TEST_CASE(ClosingTooManyTagsIsIgnored)
{
    std::ostringstream stream;
    XMLSerializer xml(stream);
    xml.openTag("Tag").closeTag();
    const std::string text = stream.str();
    xml.closeTag();
    BOOST_TEST(stream.str() == text);
}

//----------------------------------------------------------------------------//
BOOST_AUTO_TEST_CASE(SectionsAreSearchedAgainAfterChanges)
{
    WidgetLookManager& looks = WidgetLookManager::getSingleton();
    WidgetLookFeel newLook("SectionTest", "");
    newLook.addImagerySection(ImagerySection("first"));
    looks.addWidgetLook(std::move(newLook));
    WidgetLookFeel& look = *looks.getWidgetLookPointerMap().at("SectionTest");

    const SectionSpecification spec("SectionTest", "first", "", "", "");
    BOOST_TEST(&spec.getImagerySection() == &look.getImagerySection("first"));

    look.addImagerySection(ImagerySection("first"));
    BOOST_TEST(&spec.getImagerySection() == &look.getImagerySection("first"));

    look.renameImagerySection("first", "second");
    BOOST_CHECK_THROW(spec.getImagerySection(), UnknownObjectException);
    look.renameImagerySection("second", "first");
    BOOST_TEST(&spec.getImagerySection() == &look.getImagerySection("first"));

    look.clearImagerySections();
    BOOST_CHECK_THROW(spec.getImagerySection(), UnknownObjectException);

    looks.eraseWidgetLook("SectionTest");
    BOOST_CHECK_THROW(spec.getImagerySection(), UnknownObjectException);
}

BOOST_AUTO_TEST_SUITE_END()
