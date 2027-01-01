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
#include "CEGUI/widgets/ListHeaderSegment.h"

#include <boost/test/unit_test.hpp>

using namespace CEGUI;

BOOST_AUTO_TEST_SUITE(ListHeaderSegmentTests)

BOOST_AUTO_TEST_CASE(RedrawnIfTheStateChanges)
{
    TestContext test(Sizef(800.f, 600.f));
    GUIContext& context = test.d_context;
    context.setRootWindow(WindowManager::getSingleton().createWindow("DefaultWindow"));
    auto segment = static_cast<ListHeaderSegment*>(context.getRootWindow()->createChild("TaharezLook/ListHeaderSegment"));
    segment->setSize(USize(cegui_absdim(100.f), cegui_absdim(20.f)));
    segment->activate();
    context.injectMousePosition(50.f, 10.f);
    BOOST_TEST_REQUIRE(segment->isSegmentHovering());

    int redraws = 0;
    const Event::ScopedConnection connection = segment->subscribeEvent(Window::EventInvalidated, [&redraws]() { ++redraws; });

    context.injectMouseButtonDown(MouseButton::Left);
    BOOST_TEST(segment->isSegmentPushed());
    BOOST_TEST(redraws > 0);

    redraws = 0;
    context.injectMouseButtonUp(MouseButton::Left);
    BOOST_TEST(!segment->isSegmentPushed());
    BOOST_TEST(redraws > 0);

    redraws = 0;
    segment->setClickable(false);
    BOOST_TEST(redraws > 0);
}

BOOST_AUTO_TEST_CASE(DisablingTheMovementStopsIt)
{
    TestContext test(Sizef(800.f, 600.f));
    GUIContext& context = test.d_context;
    context.setRootWindow(WindowManager::getSingleton().createWindow("DefaultWindow"));
    auto segment = static_cast<ListHeaderSegment*>(context.getRootWindow()->createChild("TaharezLook/ListHeaderSegment"));
    segment->setSize(USize(cegui_absdim(100.f), cegui_absdim(20.f)));
    segment->activate();
    int stopCount = 0;
    const Event::ScopedConnection connection = segment->subscribeEvent(ListHeaderSegment::EventSegmentDragStop, [&stopCount]() { ++stopCount; });

    context.injectMousePosition(30.f, 10.f);
    context.injectMouseButtonDown(MouseButton::Left);
    context.injectMousePosition(60.f, 10.f);
    BOOST_TEST_REQUIRE(segment->isBeingDragMoved());

    segment->setDragMovingEnabled(false);
    BOOST_TEST(!segment->isBeingDragMoved());
    BOOST_TEST(!context.getInputCaptureWindow());
    context.injectMouseButtonUp(MouseButton::Left);
    BOOST_TEST(stopCount == 0); // the list header moves the column when the drag stops
}

BOOST_AUTO_TEST_SUITE_END()
