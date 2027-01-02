/***********************************************************************
 *    created:    11/6/2011
 *    author:     Martin Preisler
 *************************************************************************/
/***************************************************************************
 *   Copyright (C) 2004 - 2011 Paul D Turner & The CEGUI Development Team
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
#include "CEGUI/Exceptions.h"
#include "CEGUI/GeometryBuffer.h"
#include "CEGUI/widgets/DragContainer.h"

#include <boost/test/unit_test.hpp>

#include <memory>
#include <vector>

/*
 * Used to bring some Windows up for testing
 *
 * This is for exception safety, no matter what happens in the tests,
 * its destructor will be called
 */
struct LayoutSetupFixture : TestContext
{
    LayoutSetupFixture() :
        TestContext(CEGUI::Sizef(800.f, 600.f))
    {
        d_root = CEGUI::WindowManager::getSingleton().createWindow("DefaultWindow");
        d_root->setPosition(CEGUI::UVector2(CEGUI::UDim(0, 0), CEGUI::UDim(0, 0)));
        d_root->setSize(CEGUI::USize(CEGUI::UDim(1, 0), CEGUI::UDim(1, 0)));

        d_insideRoot = CEGUI::WindowManager::getSingleton().createWindow("DefaultWindow");
        d_insideRoot->setPosition(CEGUI::UVector2(CEGUI::UDim(0, 100), CEGUI::UDim(0, 50)));
        d_insideRoot->setSize(CEGUI::USize(CEGUI::UDim(0.5f, 0), CEGUI::UDim(0.5f, 0)));
        d_root->addChild(d_insideRoot);

        d_insideInsideRoot = CEGUI::WindowManager::getSingleton().createWindow("DefaultWindow");
        d_insideInsideRoot->setPosition(CEGUI::UVector2(CEGUI::UDim(0, 100), CEGUI::UDim(0, 50)));
        d_insideInsideRoot->setSize(CEGUI::USize(CEGUI::UDim(0.5f, 0), CEGUI::UDim(0.5f, 0)));
        d_insideRoot->addChild(d_insideInsideRoot);

        d_context.setRootWindow(d_root);
    }

    CEGUI::Window* d_root;
    CEGUI::Window* d_insideRoot;
    CEGUI::Window* d_insideInsideRoot;
};

BOOST_FIXTURE_TEST_SUITE(WindowTests, LayoutSetupFixture)

BOOST_AUTO_TEST_CASE(Defaults)
{
    /*
     * We check these to ensure we don't change them between releases, as people very likely depend on them!
     */

    BOOST_TEST(!d_root->isActive());

    BOOST_TEST(!d_root->isDisabled());
    BOOST_TEST(!d_root->isEffectiveDisabled());

    BOOST_TEST(d_root->isVisible());
    BOOST_TEST(d_root->isEffectiveVisible());
}

BOOST_AUTO_TEST_CASE(PropertyInheritance)
{
    /*
     * Alpha and Disabled state should get "inherited"/propagated to children via effective alpha/disabled
     */

    d_root->setAlpha(0.5f);
    d_insideRoot->setAlpha(0.5f);

    BOOST_TEST(d_insideInsideRoot->getEffectiveAlpha() == 0.25f);

    d_root->setAlpha(1.0f);
    d_insideRoot->setAlpha(1.0f);

    d_root->setEnabled(false);

    BOOST_TEST(d_insideRoot->isEffectiveDisabled());
    BOOST_TEST(d_insideInsideRoot->isEffectiveDisabled());

    d_root->setEnabled(true);

    BOOST_TEST(!d_insideRoot->isEffectiveDisabled());
    BOOST_TEST(!d_insideInsideRoot->isEffectiveDisabled());
}

BOOST_AUTO_TEST_CASE(UnifiedDimensions)
{
    /*
     * Basic relative UDim tests
     */
    BOOST_TEST(d_insideInsideRoot->getPixelSize() == CEGUI::Sizef(200, 150));
    BOOST_TEST(d_insideInsideRoot->getUnclippedOuterRect().get() == CEGUI::Rectf(200, 100, 400, 250));
}

BOOST_AUTO_TEST_CASE(HitTesting)
{
    /*
     * We know where the windows are so lets check whether CEGUI reports correct hits for them
     */

    BOOST_TEST(d_insideInsideRoot->isHit(glm::vec2(300, 150)));

    d_insideInsideRoot->setEnabled(false);
    BOOST_TEST(!d_insideInsideRoot->isHit(glm::vec2(300, 150), false));
    BOOST_TEST(d_insideInsideRoot->isHit(glm::vec2(300, 150), true));
    d_insideInsideRoot->setEnabled(true);

    d_root->setEnabled(false);
    BOOST_TEST(!d_insideInsideRoot->isHit(glm::vec2(300, 150), false));
    BOOST_TEST(d_insideInsideRoot->isHit(glm::vec2(300, 150), true));
    d_root->setEnabled(true);
}

BOOST_AUTO_TEST_CASE(Hierarchy)
{
    CEGUI::Window* child = d_insideInsideRoot->createChild("DefaultWindow");
    BOOST_TEST(d_insideInsideRoot->isChild(child));
    d_insideInsideRoot->destroyChild(child);

    child = d_insideInsideRoot->createChild("DefaultWindow");
    child->setDestroyedByParent(false);
    d_insideInsideRoot->removeChild(child);
    BOOST_TEST(!d_insideInsideRoot->isChild(child));
    CEGUI::WindowManager::getSingleton().destroyWindow(child);
}

BOOST_AUTO_TEST_CASE(RecursiveSearch)
{
    int previousID[3];
    previousID[0] = d_root->getID();
    previousID[1] = d_insideRoot->getID();
    previousID[2] = d_insideInsideRoot->getID();

    d_root->setID(2);
    d_insideRoot->setID(3);
    d_insideInsideRoot->setID(5);

    BOOST_TEST(d_insideInsideRoot == d_root->getChildRecursive(5)); // finding the correct window
    BOOST_TEST(d_insideRoot == d_root->getChildRecursive(3));
    BOOST_TEST(d_insideInsideRoot == d_insideRoot->getChildRecursive(5));

    BOOST_TEST(!d_root->getChildRecursive(10)); // not finding these
    BOOST_TEST(!d_root->getChildRecursive(6));
    BOOST_TEST(!d_insideRoot->getChildRecursive(10));

    d_root->setID(previousID[0]);
    d_insideRoot->setID(previousID[1]);
    d_insideInsideRoot->setID(previousID[2]);
}

BOOST_AUTO_TEST_CASE(TextIsSavedOnce)
{
    CEGUI::Window* const button = d_root->createChild("TaharezLook/Button", "button");
    button->setText("Take All");
    button->setUserString("Key", "Value");

    const CEGUI::String layout = CEGUI::WindowManager::getSingleton().getLayoutAsString(*button);

    const size_t text = layout.find("Take All");
    BOOST_TEST_REQUIRE((text != CEGUI::String::npos));
    BOOST_TEST((layout.find("Take All", text + 1) == CEGUI::String::npos));
    BOOST_TEST((layout.find("<UserString name=\"Key\" value=\"Value\"") != CEGUI::String::npos));
}

BOOST_AUTO_TEST_CASE(RemovingWindowThatIsNoChild)
{
    int removed = 0;
    const CEGUI::Event::ScopedConnection connection =
        d_root->subscribeEvent(CEGUI::Window::EventChildRemoved, [&removed]() { ++removed; });

    d_root->removeChild(d_insideInsideRoot);
    BOOST_TEST(removed == 0);
    BOOST_TEST(d_insideRoot->isChild(d_insideInsideRoot));
    BOOST_TEST(d_insideInsideRoot->getGUIContextPtr() == &d_context);

    d_root->removeChild(d_insideRoot);
    BOOST_TEST(removed == 1);
    d_root->addChild(d_insideRoot);
}

BOOST_AUTO_TEST_CASE(DeadPoolWindowDestroysAnotherWindow)
{
    CEGUI::WindowManager& manager = CEGUI::WindowManager::getSingleton();
    manager.cleanDeadPool();

    CEGUI::Window* const owner = manager.createWindow("DefaultWindow");
    CEGUI::Window* const owned = manager.createWindow("DefaultWindow");

    // The handler of the owner keeps the other window alive
    const std::weak_ptr<CEGUI::Window> alive = [&]()
    {
        const std::shared_ptr<CEGUI::Window> data(owned, [&manager](CEGUI::Window* window) { manager.destroyWindow(window); });
        owner->subscribeEvent(CEGUI::Window::EventMoved, [data]() {});
        return data;
    }();
    BOOST_TEST(!alive.expired());

    manager.destroyWindow(owner);
    manager.cleanDeadPool();
    BOOST_TEST(alive.expired());
    BOOST_TEST(manager.isDeadPoolEmpty());
    BOOST_TEST(!manager.isAlive(owned));
}

BOOST_AUTO_TEST_CASE(BisectionEndsForNegativeValues)
{
    const CEGUI::USize size(CEGUI::UDim(1, 0), CEGUI::UDim(1, 0));
    BOOST_TEST(d_insideRoot->getSizeAdjustedToContent_bisection(size, -2.f, 0.f).d_width == 0.f);
}

BOOST_AUTO_TEST_CASE(ChildOfDisabledParentHasNoFocus)
{
    CEGUI::Window* const parent = d_root->createChild("TaharezLook/Label");
    CEGUI::Window* const child = parent->createChild("TaharezLook/Editbox");
    child->activate();
    BOOST_TEST_REQUIRE(child->isFocused());

    parent->disable();
    BOOST_TEST(!child->isFocused());
    child->activate();
    BOOST_TEST(!child->isFocused());
    d_context.injectChar('a');
    BOOST_TEST(child->getText().empty());

    // The focus does not return on its own
    parent->enable();
    BOOST_TEST(!child->isFocused());
    child->activate();
    BOOST_TEST(child->isFocused());
}

BOOST_AUTO_TEST_CASE(WrongWindowRendererKeepsTheOldOne)
{
    CEGUI::Window* const slider = d_root->createChild("TaharezLook/Slider");
    const CEGUI::String name = slider->getWindowRendererName();
    BOOST_CHECK_THROW(slider->setWindowRenderer("Core/Editbox"), CEGUI::InvalidRequestException);
    BOOST_TEST(slider->getWindowRendererName() == name);
    BOOST_CHECK_THROW(slider->setWindowRenderer("Unknown"), CEGUI::UnknownObjectException);
    BOOST_TEST(slider->getWindowRendererName() == name);
    d_context.draw();
}

BOOST_AUTO_TEST_CASE(ChildIsClippedToTheResizedParent)
{
    CEGUI::Window* const parent = d_root->createChild("DefaultWindow");
    CEGUI::Window* const child = parent->createChild("TaharezLook/Button");
    parent->setArea(cegui_absdim(0.f), cegui_absdim(0.f), cegui_absdim(200.f), cegui_absdim(200.f));
    child->setArea(cegui_absdim(0.f), cegui_absdim(0.f), cegui_absdim(150.f), cegui_absdim(150.f));
    d_context.draw();
    BOOST_TEST_REQUIRE(!child->getGeometryBuffers().empty());
    BOOST_TEST(child->getGeometryBuffers().front()->getClippingRegion().right() == 150.f);

    parent->setWidth(cegui_absdim(100.f));
    d_context.draw();
    BOOST_TEST(child->getGeometryBuffers().front()->getClippingRegion().right() == 100.f);

    child->setClippedByParent(false);
    d_context.draw();
    BOOST_TEST(child->getGeometryBuffers().front()->getClippingRegion().right() == 150.f);
}

BOOST_AUTO_TEST_CASE(DestroyChildAcceptsAllDescendants)
{
    CEGUI::WindowManager& windows = CEGUI::WindowManager::getSingleton();
    CEGUI::Window* const pane = d_root->createChild("TaharezLook/ScrollablePane", "pane");
    pane->createChild("DefaultWindow", "content");
    CEGUI::Window* const second = pane->createChild("DefaultWindow", "second");
    d_root->destroyChild("pane/content");
    BOOST_TEST(!pane->isChild("content"));
    pane->destroyChild(second);
    BOOST_TEST(!pane->isChild("second"));

    CEGUI::Window* const other = windows.createWindow("DefaultWindow");
    BOOST_CHECK_THROW(d_root->destroyChild(other), CEGUI::InvalidRequestException);
    BOOST_CHECK_THROW(d_root->destroyChild(static_cast<CEGUI::Window*>(nullptr)), CEGUI::InvalidRequestException);
    BOOST_TEST(windows.isAlive(other));
    windows.destroyWindow(other);
}

BOOST_AUTO_TEST_CASE(NameWithLineBreakIsSaved)
{
    CEGUI::WindowManager& windows = CEGUI::WindowManager::getSingleton();
    CEGUI::Window* const window = windows.createWindow("DefaultWindow", "two\nlines");
    CEGUI::Window* const loaded = windows.loadLayoutFromString(windows.getLayoutAsString(*window));
    BOOST_TEST(loaded->getName() == window->getName());
    windows.destroyWindow(loaded);
    windows.destroyWindow(window);
}

BOOST_AUTO_TEST_CASE(EmptyNameRemovesTheWindowRenderer)
{
    CEGUI::Window* const window = d_root->createChild("DefaultWindow");
    window->setWindowRenderer("");
    BOOST_TEST(window->getProperty("WindowRenderer") == "");

    window->setProperty("WindowRenderer", "Core/Default");
    BOOST_TEST_REQUIRE(window->getWindowRenderer());
    window->setProperty("WindowRenderer", "");
    BOOST_TEST(!window->getWindowRenderer());
    BOOST_TEST(window->getProperty("WindowRenderer") == "");
    d_context.draw();

    CEGUI::Window* const copy = window->clone();
    BOOST_TEST(!copy->getWindowRenderer());
    CEGUI::WindowManager::getSingleton().destroyWindow(copy);
}

BOOST_AUTO_TEST_CASE(ChildrenAreDestroyedInTheirOrder)
{
    CEGUI::WindowManager& windows = CEGUI::WindowManager::getSingleton();
    CEGUI::Window* const parent = d_root->createChild("DefaultWindow");
    std::vector<CEGUI::String> destroyed;
    for (const char* const name : {"First", "Second", "Third"})
        parent->createChild("DefaultWindow", name)->subscribeEvent(CEGUI::Window::EventDestructionStarted,
            [&destroyed, name] { destroyed.push_back(name); });

    windows.destroyWindow(parent);
    BOOST_TEST(destroyed == std::vector<CEGUI::String>({"First", "Second", "Third"}), boost::test_tools::per_element());
}

BOOST_AUTO_TEST_CASE(RangeChildrenAndFindChildAs)
{
    CEGUI::Window* const parent = d_root->createChild("DefaultWindow");
    CEGUI::Window* const first = parent->createChild("DefaultWindow", "First");
    first->setID(101);
    CEGUI::Window* const second = parent->createChild("DragContainer", "Drag");
    second->setID(102);

    std::vector<CEGUI::String> names;
    for (CEGUI::Window* child : parent->getChildren())
        names.push_back(child->getName());
    BOOST_TEST(names == std::vector<CEGUI::String>({"First", "Drag"}), boost::test_tools::per_element());
    BOOST_TEST(parent->getChildElements().size() == 2u);

    BOOST_TEST(parent->findChildAs<CEGUI::Window>("First") == first);
    BOOST_TEST(parent->findChildAs<CEGUI::Window>(101u) == first);
    BOOST_TEST(parent->findChildAs<CEGUI::DragContainer>("Drag") == second);
    BOOST_TEST(parent->findChildAs<CEGUI::DragContainer>(102u) == second);
    BOOST_TEST(parent->findChildAs<CEGUI::DragContainer>("First") == nullptr);
    BOOST_TEST(parent->findChildAs<CEGUI::DragContainer>("Missing") == nullptr);
    BOOST_TEST(parent->findChildAs<CEGUI::DragContainer>(999u) == nullptr);
}

BOOST_AUTO_TEST_SUITE_END()
