/***************************************************************************
 *   Copyright (C) 2004 - 2026 Paul D Turner & The CEGUI Development Team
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
#include "CEGUI/GUIContext.h"
#include "CEGUI/Renderer.h"
#include "CEGUI/System.h"
#include "CEGUI/WindowManager.h"
#include "CEGUI/widgets/Slider.h"
#include "CEGUI/widgets/Thumb.h"

#include <boost/test/unit_test.hpp>

namespace tt = boost::test_tools;

struct SliderFixture
{
    SliderFixture() :
        d_context(CEGUI::System::getSingleton().createGUIContext(
            CEGUI::System::getSingleton().getRenderer()->getDefaultRenderTarget())),
        d_slider(static_cast<CEGUI::Slider*>(CEGUI::WindowManager::getSingleton().createWindow("TaharezLook/Slider")))
    {
        // The range is not a multiple of the step size: 0, 4, 8, 10
        d_slider->setMaximumValue(10.0);
        d_slider->setStepSize(4.0);
        d_slider->setDiscrete(true);

        // The active window receives the mouse wheel events
        d_context.setRootWindow(d_slider);
        d_slider->activate();
    }

    ~SliderFixture()
    {
        CEGUI::WindowManager::getSingleton().destroyWindow(d_slider);
        CEGUI::System::getSingleton().destroyGUIContext(d_context);
    }

    void checkScroll(float delta, double expectedValue)
    {
        d_context.injectMouseWheelChange(delta);
        BOOST_TEST(d_slider->getCurrentValue() == expectedValue, tt::tolerance(1e-6));
    }

    CEGUI::GUIContext& d_context;
    CEGUI::Slider* d_slider;
};

BOOST_FIXTURE_TEST_SUITE(Slider, SliderFixture)

BOOST_AUTO_TEST_CASE(RoundToStep)
{
    BOOST_TEST(d_slider->roundToStep(-1.0) == 0.0);
    BOOST_TEST(d_slider->roundToStep(1.9) == 0.0);
    BOOST_TEST(d_slider->roundToStep(2.1) == 4.0);
    BOOST_TEST(d_slider->roundToStep(8.9) == 8.0);
    BOOST_TEST(d_slider->roundToStep(9.1) == 10.0);
    BOOST_TEST(d_slider->roundToStep(11.0) == 10.0);

    d_slider->setStepSize(0.0);
    BOOST_TEST(d_slider->roundToStep(3.3) == 3.3);
}

BOOST_AUTO_TEST_CASE(StepsReachMaximumAndReturn)
{
    checkScroll(1.f, 4.0);
    checkScroll(1.f, 8.0);
    checkScroll(1.f, 10.0);
    checkScroll(1.f, 10.0);
    checkScroll(-1.f, 8.0);
    checkScroll(-1.f, 4.0);
    checkScroll(-1.f, 0.0);
}

BOOST_AUTO_TEST_CASE(RangeIsMultipleOfStepSize)
{
    d_slider->setMaximumValue(0.9);
    d_slider->setStepSize(0.3);
    d_slider->setCurrentValue(0.9);

    checkScroll(-1.f, 0.6);
    checkScroll(-1.f, 0.3);
    checkScroll(2.f, 0.9);
}

BOOST_AUTO_TEST_CASE(ThumbFillsTheTrack)
{
    d_slider->setCurrentValue(4.0);
    const auto* const renderer = static_cast<const CEGUI::SliderWindowRenderer*>(d_slider->getWindowRenderer());
    for (const float height : {d_slider->getThumb()->getPixelSize().d_height, 5.f})
    {
        d_slider->setSize(CEGUI::USize(cegui_absdim(16.f), cegui_absdim(height)));
        BOOST_TEST(renderer->getValueFromThumb() == 4.0, tt::tolerance(1e-6));
    }
}

BOOST_AUTO_TEST_CASE(ThumbStaysInsideASliderThatIsTooSmall)
{
    CEGUI::System::getSingleton().notifyDisplaySizeChanged(CEGUI::Sizef(800.f, 600.f));
    // The thumb does not fit in the track, so the value should not move it
    d_slider->setSize(CEGUI::USize(cegui_absdim(4.f), cegui_absdim(4.f)));
    d_slider->getThumb()->setSize(CEGUI::USize(cegui_absdim(10.f), cegui_absdim(10.f)));
    d_slider->setCurrentValue(0.f);
    const CEGUI::UVector2 position = d_slider->getThumb()->getPosition();
    d_slider->setCurrentValue(10.f);
    BOOST_TEST(d_slider->getThumb()->getPosition() == position);
}

BOOST_AUTO_TEST_SUITE_END()
