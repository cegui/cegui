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
#include "CEGUI/widgets/PushButton.h"
#include "CEGUI/widgets/Scrollbar.h"
#include "CEGUI/widgets/Thumb.h"

#include <boost/test/unit_test.hpp>

using namespace CEGUI;

struct ScrollbarFixture : TestContext
{
    ScrollbarFixture() : TestContext(Sizef(800.f, 600.f))
    {
        d_context.setRootWindow(WindowManager::getSingleton().createWindow("DefaultWindow"));
        d_scrollbar = static_cast<Scrollbar*>(d_context.getRootWindow()->createChild("TaharezLook/VerticalScrollbar"));
        d_scrollbar->setSize(USize(cegui_absdim(20.f), cegui_absdim(300.f)));
        d_scrollbar->setDocumentSize(1000.f);
        d_scrollbar->setPageSize(100.f);
        d_scrollbar->setStepSize(10.f);
    }

    void moveTo(const Window& window)
    {
        const Rectf area = window.getUnclippedOuterRect().get();
        d_context.injectMousePosition((area.left() + area.right()) * 0.5f, (area.top() + area.bottom()) * 0.5f);
    }

    void click()
    {
        d_context.injectMouseButtonDown(MouseButton::Left);
        d_context.injectMouseButtonUp(MouseButton::Left);
    }

    Scrollbar* d_scrollbar;
};

BOOST_FIXTURE_TEST_SUITE(ScrollbarTests, ScrollbarFixture)

BOOST_AUTO_TEST_CASE(PositionStaysInTheDocument)
{
    BOOST_TEST(d_scrollbar->getMaxScrollPosition() == 900.f);
    d_scrollbar->setScrollPosition(2000.f);
    BOOST_TEST(d_scrollbar->getScrollPosition() == 900.f);
    d_scrollbar->setScrollPosition(-5.f);
    BOOST_TEST(d_scrollbar->getScrollPosition() == 0.f);

    d_scrollbar->setUnitIntervalScrollPosition(0.5f);
    BOOST_TEST(d_scrollbar->getScrollPosition() == 450.f);
    BOOST_TEST(d_scrollbar->getUnitIntervalScrollPosition() == 0.5f);

    d_scrollbar->scrollForwardsByPage();
    BOOST_TEST(d_scrollbar->getScrollPosition() == 550.f);
    d_scrollbar->setOverlapSize(20.f);
    d_scrollbar->scrollBackwardsByPage();
    BOOST_TEST(d_scrollbar->getScrollPosition() == 470.f);
}

BOOST_AUTO_TEST_CASE(EndLockFollowsTheDocument)
{
    d_scrollbar->setEndLockEnabled(true);
    d_scrollbar->setDocumentSize(1100.f);
    BOOST_TEST(d_scrollbar->getScrollPosition() == 0.f);

    d_scrollbar->setUnitIntervalScrollPosition(1.f);
    d_scrollbar->setDocumentSize(1500.f);
    BOOST_TEST(d_scrollbar->getScrollPosition() == 1400.f);
}

BOOST_AUTO_TEST_CASE(MouseInput)
{
    moveTo(*d_scrollbar->getIncreaseButton());
    click();
    BOOST_TEST(d_scrollbar->getScrollPosition() == 10.f);
    d_context.injectMouseWheelChange(-2.f);
    BOOST_TEST(d_scrollbar->getScrollPosition() == 30.f);

    moveTo(*d_scrollbar->getDecreaseButton());
    click();
    BOOST_TEST(d_scrollbar->getScrollPosition() == 20.f);

    // The middle of the track is below the thumb
    moveTo(*d_scrollbar);
    click();
    BOOST_TEST(d_scrollbar->getScrollPosition() == 120.f);
}

BOOST_AUTO_TEST_CASE(DraggedThumb)
{
    int started = 0;
    int ended = 0;
    const Event::ScopedConnection startConnection = d_scrollbar->subscribeEvent(Scrollbar::EventThumbTrackStarted, [&started]() { ++started; });
    const Event::ScopedConnection endConnection = d_scrollbar->subscribeEvent(Scrollbar::EventThumbTrackEnded, [&ended]() { ++ended; });

    moveTo(*d_scrollbar->getThumb());
    d_context.injectMouseButtonDown(MouseButton::Left);
    d_context.injectMouseMove(0.f, 50.f);
    const float position = d_scrollbar->getScrollPosition();
    BOOST_TEST(position > 0.f);
    BOOST_TEST(position < 900.f);
    d_context.injectMouseMove(0.f, 400.f);
    BOOST_TEST(d_scrollbar->getScrollPosition() == 900.f);
    d_context.injectMouseButtonUp(MouseButton::Left);
    BOOST_TEST(started == 1);
    BOOST_TEST(ended == 1);
}

BOOST_AUTO_TEST_CASE(SmoothWheelScrolling)
{
    Scrollbar::setWheelScrollTime(1.f);
    moveTo(*d_scrollbar);
    d_context.injectMouseWheelChange(-10.f);
    BOOST_TEST(d_scrollbar->getScrollPosition() == 0.f);
    BOOST_TEST(d_scrollbar->getTargetScrollPosition() == 100.f);

    d_context.injectTimePulse(0.5f);
    BOOST_TEST(d_scrollbar->getScrollPosition() > 0.f);
    BOOST_TEST(d_scrollbar->getScrollPosition() < 100.f);
    d_context.injectTimePulse(0.6f);
    BOOST_TEST(d_scrollbar->getScrollPosition() == 100.f);
    Scrollbar::setWheelScrollTime(0.f);
}

BOOST_AUTO_TEST_SUITE_END()
