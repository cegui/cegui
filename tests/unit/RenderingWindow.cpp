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
#include "CEGUI/GeometryBuffer.h"
#include "CEGUI/RenderEffect.h"
#include "CEGUI/RenderTarget.h"
#include "CEGUI/RenderEffectManager.h"
#include "CEGUI/RenderingWindow.h"
#include "CEGUI/WindowFactoryManager.h"
#include "CEGUI/WindowManager.h"
#include "CEGUI/widgets/FrameWindow.h"
#include "TestContext.h"

#include <boost/test/unit_test.hpp>
#include <glm/gtc/quaternion.hpp>

using namespace CEGUI;
namespace tt = boost::test_tools;

namespace
{
const glm::quat QuarterTurn = glm::angleAxis(glm::radians(90.f), glm::vec3(0, 0, 1));

//! Counts the existing effects
struct CountedEffect : RenderEffect
{
    explicit CountedEffect(CEGUI::Window*) { ++s_count; }
    ~CountedEffect() override { --s_count; }

    int getPassCount() const override { return 1; }
    void performPreRenderFunctions(const int) override {}
    void performPostRenderFunctions() override {}
    bool realiseGeometry(CEGUI::RenderingWindow&, GeometryBuffer&) override { return true; }
    bool update(const float, CEGUI::RenderingWindow&) override { return true; }

    static inline int s_count = 0;
};

//! Registers the window type "Test/WithEffect" with a render effect, like a scheme does
struct EffectMapping
{
    EffectMapping()
    {
        RenderEffectManager::getSingleton().addEffect<CountedEffect>("CountedEffect");
        WindowFactoryManager::getSingleton().addFalagardWindowMapping(
            "Test/WithEffect", "DefaultWindow", "TaharezLook/Label", "Core/Default", "CountedEffect");
    }

    ~EffectMapping()
    {
        WindowManager::getSingleton().cleanDeadPool();
        WindowFactoryManager::getSingleton().removeFalagardWindowMapping("Test/WithEffect");
        RenderEffectManager::getSingleton().removeEffect("CountedEffect");
    }
};

RenderEffect* getEffect(const CEGUI::Window& window)
{
    RenderingSurface* const surface = window.getRenderingSurface();
    return (surface && surface->isRenderingWindow()) ?
        static_cast<CEGUI::RenderingWindow*>(surface)->getRenderEffect() : nullptr;
}

struct RenderingWindowFixture
{
    RenderingWindowFixture()
    {
        d_root->setSize(USize(cegui_reldim(1), cegui_reldim(1)));
        d_gui.setRootWindow(d_root);
    }

    static void place(CEGUI::Window& window, float x, float y, float width, float height)
    {
        window.setArea(UVector2(cegui_absdim(x), cegui_absdim(y)), USize(cegui_absdim(width), cegui_absdim(height)));
    }

    EffectMapping d_mapping;
    TestContext d_context{Sizef(800, 600)};
    GUIContext& d_gui = d_context.d_context;
    CEGUI::Window* const d_root = WindowManager::getSingleton().createWindow("DefaultWindow");
};
}

BOOST_FIXTURE_TEST_SUITE(RenderingWindowTests, RenderingWindowFixture)

BOOST_AUTO_TEST_CASE(EffectOfTheWindowTypeIsApplied)
{
    CEGUI::Window* const window = d_root->createChild("Test/WithEffect");

    BOOST_TEST(getEffect(*window));
    BOOST_TEST(CountedEffect::s_count == 1);
}

BOOST_AUTO_TEST_CASE(EffectOfTheWindowTypeFollowsTheSurface)
{
    CEGUI::Window* const window = d_root->createChild("Test/WithEffect");

    window->setUsingAutoRenderingSurface(false);
    BOOST_TEST(CountedEffect::s_count == 0);

    window->setUsingAutoRenderingSurface(true);
    BOOST_TEST(getEffect(*window));

    d_root->removeChild(window);
    BOOST_TEST(CountedEffect::s_count == 0);

    d_root->addChild(window);
    BOOST_TEST(getEffect(*window));

    d_root->destroyChild(window);
    WindowManager::getSingleton().cleanDeadPool();
    BOOST_TEST(CountedEffect::s_count == 0);
}

BOOST_AUTO_TEST_CASE(RotatedFrameFollowsTheCursor)
{
    auto* const frame = static_cast<FrameWindow*>(d_root->createChild("TaharezLook/FrameWindow"));
    place(*frame, 300, 200, 200, 100);
    frame->setUsingAutoRenderingSurface(true);
    frame->setPivot(UVector3(cegui_reldim(0.5f), cegui_reldim(0.5f), cegui_absdim(0)));
    frame->setRotation(QuarterTurn);

    // The titlebar is at the right side now
    d_gui.injectMousePosition(440, 250);
    d_gui.injectMouseButtonDown(MouseButton::Left);
    d_gui.injectMousePosition(460, 260);
    d_gui.injectMousePosition(470, 270);
    d_gui.injectMouseButtonUp(MouseButton::Left);

    const glm::vec2 position = frame->getUnclippedOuterRect().get().getPosition();
    BOOST_TEST(position.x - 330 == 0.f, tt::tolerance(1.f));
    BOOST_TEST(position.y - 220 == 0.f, tt::tolerance(1.f));
}

BOOST_AUTO_TEST_CASE(RotationKeepsTheSurfaceSetting)
{
    CEGUI::Window* const window = d_root->createChild("TaharezLook/Button");

    window->setRotation(QuarterTurn);
    BOOST_TEST(window->getRenderingSurface());
    BOOST_TEST(!window->isUsingAutoRenderingSurface());
    BOOST_TEST(window->getProperty("AutoRenderingSurface") == "false");

    window->setRotation(glm::quat(-1, 0, 0, 0));
    BOOST_TEST(!window->getRenderingSurface());

    // The setting keeps the surface
    window->setRotation(QuarterTurn);
    window->setUsingAutoRenderingSurface(true);
    RenderingSurface* const surface = window->getRenderingSurface();
    window->setRotation(glm::quat(1, 0, 0, 0));
    BOOST_TEST(window->getRenderingSurface() == surface);

    // The rotation keeps the surface
    window->setRotation(QuarterTurn);
    window->setUsingAutoRenderingSurface(false);
    BOOST_TEST(window->getRenderingSurface() == surface);
    window->setRotation(glm::quat(1, 0, 0, 0));
    BOOST_TEST(!window->getRenderingSurface());
}

BOOST_AUTO_TEST_CASE(RotationOfADetachedWindowIsUsedLater)
{
    CEGUI::Window* const window = d_root->createChild("TaharezLook/Button");
    d_root->removeChild(window);
    window->setRotation(QuarterTurn);
    BOOST_TEST(!window->getRenderingSurface());

    d_root->addChild(window);
    auto* const surface = static_cast<CEGUI::RenderingWindow*>(window->getRenderingSurface());
    BOOST_TEST_REQUIRE(surface);
    BOOST_TEST((surface->getRotation() == QuarterTurn));
    d_gui.draw();

    d_root->removeChild(window);
    BOOST_TEST(!window->getRenderingSurface());
    d_root->addChild(window);
    BOOST_TEST(window->getRenderingSurface());
}

BOOST_AUTO_TEST_CASE(ManualSurfaceOfARotatedWindowIsKept)
{
    CEGUI::Window* const window = d_root->createChild("TaharezLook/Button");
    window->setRotation(QuarterTurn);

    Renderer& renderer = *System::getSingleton().getRenderer();
    TextureTarget* const target = renderer.createTextureTarget(false);
    CEGUI::RenderingWindow& manual = d_gui.createRenderingWindow(*target);
    window->setRenderingSurface(&manual);
    window->setRotation(glm::quat(1, 0, 0, 0));
    BOOST_TEST(window->getRenderingSurface() == &manual);
    window->setRotation(QuarterTurn);
    BOOST_TEST((manual.getRotation() == QuarterTurn));

    window->setRenderingSurface(nullptr);
    BOOST_TEST(!window->getRenderingSurface());
    d_gui.destroyRenderingWindow(manual);
    renderer.destroyTextureTarget(target);
}

BOOST_AUTO_TEST_CASE(RotatedChildMovesWithItsParent)
{
    CEGUI::Window* const parent = d_root->createChild("TaharezLook/Button");
    place(*parent, 100, 100, 200, 200);
    parent->setUsingAutoRenderingSurface(true);

    // A horizontal bar that is drawn as a vertical one, its centre is the centre of the parent
    CEGUI::Window* const bar = parent->createChild("TaharezLook/Button");
    place(*bar, 50, 95, 100, 10);
    bar->setUsingAutoRenderingSurface(true);
    bar->setPivot(UVector3(cegui_reldim(0.5f), cegui_reldim(0.5f), cegui_absdim(0)));
    bar->setRotation(QuarterTurn);
    CEGUI::Window* const content = bar->createChild("TaharezLook/Button");
    content->setSize(USize(cegui_reldim(1), cegui_reldim(1)));
    BOOST_TEST(d_root->getTargetChildAtPosition(glm::vec2(200, 240)) == content);

    parent->setPosition(UVector2(cegui_absdim(150), cegui_absdim(100)));

    BOOST_TEST(d_root->getTargetChildAtPosition(glm::vec2(250, 240)) == content);
    BOOST_TEST(d_root->getTargetChildAtPosition(glm::vec2(200, 240)) == parent);
}

BOOST_AUTO_TEST_CASE(MovingRequestsARedraw)
{
    CEGUI::Window* const window = d_root->createChild("TaharezLook/Button");
    place(*window, 100, 100, 200, 200);
    d_gui.draw();
    BOOST_TEST(!d_gui.isRedrawNeeded());

    window->setPosition(UVector2(cegui_absdim(100), cegui_absdim(100)));
    BOOST_TEST(!d_gui.isRedrawNeeded());

    window->setPosition(UVector2(cegui_absdim(150), cegui_absdim(100)));
    BOOST_TEST(d_gui.isRedrawNeeded());
    BOOST_TEST(!d_gui.isDirty());

    d_gui.draw();
    BOOST_TEST(!d_gui.isRedrawNeeded());
}

BOOST_AUTO_TEST_CASE(TransformingASurfaceRequestsARedraw)
{
    CEGUI::Window* const window = d_root->createChild("TaharezLook/Button");
    place(*window, 100, 100, 200, 200);
    window->setUsingAutoRenderingSurface(true);
    d_gui.draw();
    BOOST_TEST(!d_gui.isRedrawNeeded());

    window->setPosition(UVector2(cegui_absdim(150), cegui_absdim(100)));
    BOOST_TEST(d_gui.isRedrawNeeded());
    BOOST_TEST(!d_gui.isDirty());

    d_gui.draw();
    window->setRotation(QuarterTurn);
    BOOST_TEST(d_gui.isRedrawNeeded());

    d_gui.draw();
    window->setPivot(UVector3(cegui_reldim(0), cegui_reldim(0), cegui_absdim(0)));
    BOOST_TEST(d_gui.isRedrawNeeded());

    d_gui.draw();
    BOOST_TEST(!d_gui.isRedrawNeeded());
}

BOOST_AUTO_TEST_CASE(NestedSurfaceUpdatesItsOwner)
{
    CEGUI::Window* const parent = d_root->createChild("TaharezLook/Button");
    place(*parent, 100, 100, 200, 200);
    parent->setUsingAutoRenderingSurface(true);
    CEGUI::Window* const child = parent->createChild("TaharezLook/Button");
    place(*child, 10, 10, 50, 50);
    child->setUsingAutoRenderingSurface(true);
    d_gui.draw();
    BOOST_TEST(!parent->getRenderingSurface()->isInvalidated());

    parent->setPosition(UVector2(cegui_absdim(150), cegui_absdim(100)));
    BOOST_TEST(!parent->getRenderingSurface()->isInvalidated());

    child->setRotation(QuarterTurn);
    BOOST_TEST(parent->getRenderingSurface()->isInvalidated());
    BOOST_TEST(d_gui.isDirty());
}

BOOST_AUTO_TEST_CASE(OnlyAVisibleCursorRequestsARedraw)
{
    d_gui.setDefaultCursorImage("TaharezLook/MouseArrow");
    d_gui.draw();
    BOOST_TEST(!d_gui.isRedrawNeeded());

    d_gui.setCursorPosition(glm::vec2(20, 20));
    BOOST_TEST(d_gui.isRedrawNeeded());
    d_gui.draw();
    d_gui.setCursorPosition(glm::vec2(20, 20));
    BOOST_TEST(!d_gui.isRedrawNeeded());

    d_gui.setCursorVisible(false);
    BOOST_TEST(d_gui.isRedrawNeeded());
    d_gui.draw();
    d_gui.setCursorPosition(glm::vec2(30, 30));
    BOOST_TEST(!d_gui.isRedrawNeeded());
}

BOOST_AUTO_TEST_CASE(PointOfATiltedSurfaceIsFound)
{
    Renderer& renderer = *System::getSingleton().getRenderer();
    const RenderTarget& target = renderer.getDefaultRenderTarget();
    const glm::vec2 centre(target.getArea().getWidth() * 0.5f, target.getArea().getHeight() * 0.5f);
    const float viewDistance = centre.y / std::tan(glm::radians(15.f));
    GeometryBuffer& buffer = renderer.createGeometryBufferTextured();
    buffer.setTranslation(glm::vec3(10.f, 5.f, 0.f));
    buffer.setPivot(glm::vec3(20.f, 15.f, 0.f));

    for (const glm::vec3& axis : { glm::vec3(1, 0, 0), glm::vec3(0, 1, 0), glm::vec3(0, 0, 1) })
    {
        buffer.setRotation(glm::angleAxis(0.5f, axis));
        const glm::vec2 expected(5.f, 25.f);
        const glm::vec4 world = buffer.getModelMatrix() * glm::vec4(expected, 0.f, 1.f);
        const glm::vec2 onScreen = centre + (glm::vec2(world) - centre) * viewDistance / (viewDistance + world.z);

        glm::vec2 point(0.f);
        target.unprojectPoint(buffer, onScreen, point);
        BOOST_TEST(point.x == expected.x, tt::tolerance(0.01f));
        BOOST_TEST(point.y == expected.y, tt::tolerance(0.01f));
    }
    renderer.destroyGeometryBuffer(buffer);
}

BOOST_AUTO_TEST_CASE(SecondViewport)
{
    System& system = System::getSingleton();
    Renderer& renderer = *system.getRenderer();
    RenderTarget* const target = renderer.createViewportTarget(Rectf(100.f, 50.f, 500.f, 350.f));
    BOOST_TEST_REQUIRE(target);
    GUIContext& context = system.createGUIContext(*target);
    BOOST_TEST(context.getSurfaceSize() == Sizef(400.f, 300.f));

    Window* const root = WindowManager::getSingleton().createWindow("DefaultWindow");
    context.setRootWindow(root);
    BOOST_TEST(root->getPixelSize() == Sizef(400.f, 300.f));
    context.draw();

    system.destroyGUIContext(context);
    renderer.destroyViewportTarget(target);
    renderer.destroyViewportTarget(nullptr);
    WindowManager::getSingleton().destroyWindow(root);
}

BOOST_AUTO_TEST_SUITE_END()
