/***********************************************************************
 *    created:    21/4/2013
 *    author:     Martin Preisler
 *************************************************************************/
/***************************************************************************
 *   Copyright (C) 2004 - 2013 Paul D Turner & The CEGUI Development Team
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

#include "CEGUI/Window.h"
#include "CEGUI/WindowManager.h"
#include "CEGUI/Animation.h"
#include "CEGUI/AnimationInstance.h"
#include "CEGUI/AnimationManager.h"
#include "CEGUI/Affector.h"
#include "CEGUI/KeyFrame.h"

#include "CEGUI/Exceptions.h"

#include <boost/test/data/monomorphic.hpp>
#include <boost/test/data/test_case.hpp>
#include <boost/test/unit_test.hpp>

#include <limits>

namespace bdata = boost::unit_test::data;

namespace tt = boost::test_tools;

struct SampleAnimationSetupFixture
{
    SampleAnimationSetupFixture()
    {
        {
            d_zeroToOne = CEGUI::AnimationManager::getSingleton().createAnimation("ZeroToOne");
            d_zeroToOne->setDuration(1.0f);
            CEGUI::Affector* affector = d_zeroToOne->createAffector("Alpha", "float");
            affector->createKeyFrame(0.0f, "0");
            affector->createKeyFrame(1.0f, "1");
        }
        {
            d_zeroDuration = CEGUI::AnimationManager::getSingleton().createAnimation("ZeroLength");
            d_zeroDuration->setDuration(0.0f);
            d_zeroDuration->createAffector("Alpha", "float");
        }
    }

    ~SampleAnimationSetupFixture()
    {
        CEGUI::AnimationManager::getSingleton().destroyAnimation(d_zeroToOne);
        CEGUI::AnimationManager::getSingleton().destroyAnimation(d_zeroDuration);
    }

    CEGUI::Animation* d_zeroToOne;
    CEGUI::Animation* d_zeroDuration;
};

BOOST_FIXTURE_TEST_SUITE(AnimationSystemTests, SampleAnimationSetupFixture)

BOOST_AUTO_TEST_CASE(SkipFirstStep)
{
    CEGUI::AnimationInstance* instance = CEGUI::AnimationManager::getSingleton().instantiateAnimation(d_zeroToOne);
    d_zeroToOne->setReplayMode(CEGUI::Animation::ReplayMode::PlayOnce);

    instance->start(true);
    BOOST_TEST(instance->getPosition() == 0.0f);
    instance->step(123.0f);
    BOOST_TEST(instance->getPosition() == 0.0f);

    CEGUI::AnimationManager::getSingleton().destroyAnimationInstance(instance);
}

BOOST_AUTO_TEST_CASE(PlayOnceReplayMode)
{
    CEGUI::AnimationInstance* instance = CEGUI::AnimationManager::getSingleton().instantiateAnimation(d_zeroToOne);
    d_zeroToOne->setReplayMode(CEGUI::Animation::ReplayMode::PlayOnce);

    instance->start(false);
    BOOST_TEST(instance->getPosition() == 0.f, tt::tolerance(0.0001f));
    instance->step(0.0f);
    BOOST_TEST(instance->getPosition() == 0.f, tt::tolerance(0.0001f));
    instance->step(0.5f);
    BOOST_TEST(instance->getPosition() == 0.5f, tt::tolerance(1e-6f));
    instance->step(0.5f);
    BOOST_TEST(instance->getPosition() == 1.0f, tt::tolerance(1e-6f));
    instance->step(1.0f);
    BOOST_TEST(instance->getPosition() == 1.0f, tt::tolerance(1e-6f));

    CEGUI::AnimationManager::getSingleton().destroyAnimationInstance(instance);
}

BOOST_AUTO_TEST_CASE(PlayLoopReplayMode)
{
    CEGUI::AnimationInstance* instance = CEGUI::AnimationManager::getSingleton().instantiateAnimation(d_zeroToOne);
    d_zeroToOne->setReplayMode(CEGUI::Animation::ReplayMode::Loop);

    instance->start(false);
    BOOST_TEST(instance->getPosition() == 0.f, tt::tolerance(0.0001f));
    instance->step(0.0f);
    BOOST_TEST(instance->getPosition() == 0.f, tt::tolerance(0.0001f));
    instance->step(0.5f);
    BOOST_TEST(instance->getPosition() == 0.5f, tt::tolerance(1e-6f));
    instance->step(0.5f);
    BOOST_TEST(instance->getPosition() == 1.0f, tt::tolerance(1e-6f));
    instance->step(0.3f);
    BOOST_TEST(instance->getPosition() == 0.3f, tt::tolerance(1e-6f));
    instance->step(0.7f);
    BOOST_TEST(instance->getPosition() == 1.0f, tt::tolerance(1e-6f));

    CEGUI::AnimationManager::getSingleton().destroyAnimationInstance(instance);
}

BOOST_AUTO_TEST_CASE(DestroyInstanceInEventHandler)
{
    using CEGUI::AnimationInstance;
    using ReplayMode = CEGUI::Animation::ReplayMode;
    auto& manager = CEGUI::AnimationManager::getSingleton();
    const size_t instanceCount = manager.getNumAnimationInstances();

    const auto check = [&](CEGUI::Animation* definition, const CEGUI::String& eventName, ReplayMode mode)
    {
        BOOST_TEST_CONTEXT(eventName)
        {
            CEGUI::EventSet receiver;
            receiver.subscribeEvent(eventName, [&manager](const CEGUI::EventArgs& args)
            {
                manager.destroyAnimationInstance(static_cast<const CEGUI::AnimationEventArgs&>(args).instance);
            });

            definition->setReplayMode(mode);
            for (int i = 0; i < 2; ++i)
            {
                AnimationInstance* instance = manager.instantiateAnimation(definition);
                instance->setEventReceiver(&receiver);
                instance->start(false);
            }

            manager.autoStepInstances(0.8f);
            manager.autoStepInstances(0.8f);
            BOOST_TEST(manager.getNumAnimationInstances() == instanceCount);
        }
    };

    check(d_zeroToOne, AnimationInstance::EventAnimationStopped, ReplayMode::PlayOnce);
    check(d_zeroToOne, AnimationInstance::EventAnimationEnded, ReplayMode::PlayOnce);
    check(d_zeroToOne, AnimationInstance::EventAnimationLooped, ReplayMode::Loop);
    check(d_zeroToOne, AnimationInstance::EventAnimationLooped, ReplayMode::Bounce);
    check(d_zeroDuration, AnimationInstance::EventAnimationStarted, ReplayMode::PlayOnce);
}

BOOST_AUTO_TEST_CASE(DestroyTargetInPropertyHandler)
{
    auto& manager = CEGUI::AnimationManager::getSingleton();
    auto& windowManager = CEGUI::WindowManager::getSingleton();
    const size_t instanceCount = manager.getNumAnimationInstances();
    d_zeroToOne->setReplayMode(CEGUI::Animation::ReplayMode::PlayOnce);

    CEGUI::Window* window = windowManager.createWindow("DefaultWindow");
    window->subscribeEvent(CEGUI::Window::EventAlphaChanged, [&windowManager, window]
    {
        windowManager.destroyWindow(window);
    });

    CEGUI::AnimationInstance* instance = manager.instantiateAnimation(d_zeroToOne);
    instance->setTargetWindow(window);
    instance->start(false);
    instance->step(0.5f);
    BOOST_TEST(manager.getNumAnimationInstances() == instanceCount);
}

BOOST_AUTO_TEST_CASE(PlayBounceReplayMode)
{
    CEGUI::AnimationInstance* instance = CEGUI::AnimationManager::getSingleton().instantiateAnimation(d_zeroToOne);
    d_zeroToOne->setReplayMode(CEGUI::Animation::ReplayMode::Bounce);

    instance->start(false);
    BOOST_TEST(instance->getPosition() == 0.f, tt::tolerance(0.0001f));
    instance->step(0.0f);
    BOOST_TEST(instance->getPosition() == 0.f, tt::tolerance(0.0001f));
    instance->step(0.5f);
    BOOST_TEST(instance->getPosition() == 0.5f, tt::tolerance(1e-6f));
    instance->step(0.5f);
    BOOST_TEST(instance->getPosition() == 1.0f, tt::tolerance(1e-6f));
    instance->step(0.3f);
    BOOST_TEST(instance->getPosition() == 0.7f, tt::tolerance(1e-6f));
    instance->step(0.7f);
    BOOST_TEST(instance->getPosition() == 0.f, tt::tolerance(0.0001f));

    CEGUI::AnimationManager::getSingleton().destroyAnimationInstance(instance);
}

BOOST_AUTO_TEST_CASE(ZeroDurationReplayModes)
{
    {
        CEGUI::AnimationInstance* instance = CEGUI::AnimationManager::getSingleton().instantiateAnimation(d_zeroDuration);
        d_zeroDuration->setReplayMode(CEGUI::Animation::ReplayMode::PlayOnce);

        instance->start(false);
        BOOST_TEST(instance->getPosition() == 0.f, tt::tolerance(0.0001f));
        instance->step(0.0f);
        BOOST_TEST(instance->getPosition() == 0.f, tt::tolerance(0.0001f));
        instance->step(0.5f);
        BOOST_TEST(instance->getPosition() == 0.f, tt::tolerance(0.0001f));

        CEGUI::AnimationManager::getSingleton().destroyAnimationInstance(instance);
    }
    {
        CEGUI::AnimationInstance* instance = CEGUI::AnimationManager::getSingleton().instantiateAnimation(d_zeroDuration);
        d_zeroDuration->setReplayMode(CEGUI::Animation::ReplayMode::Loop);

        instance->start(false);
        BOOST_TEST(instance->getPosition() == 0.f, tt::tolerance(0.0001f));
        instance->step(0.0f);
        BOOST_TEST(instance->getPosition() == 0.f, tt::tolerance(0.0001f));
        instance->step(0.5f);
        BOOST_TEST(instance->getPosition() == 0.f, tt::tolerance(0.0001f));

        CEGUI::AnimationManager::getSingleton().destroyAnimationInstance(instance);
    }
    {
        CEGUI::AnimationInstance* instance = CEGUI::AnimationManager::getSingleton().instantiateAnimation(d_zeroDuration);
        d_zeroDuration->setReplayMode(CEGUI::Animation::ReplayMode::Bounce);

        instance->start(false);
        BOOST_TEST(instance->getPosition() == 0.f, tt::tolerance(0.0001f));
        instance->step(0.0f);
        BOOST_TEST(instance->getPosition() == 0.f, tt::tolerance(0.0001f));
        instance->step(0.5f);
        BOOST_TEST(instance->getPosition() == 0.f, tt::tolerance(0.0001f));

        CEGUI::AnimationManager::getSingleton().destroyAnimationInstance(instance);
    }
}

BOOST_AUTO_TEST_CASE(StartWithoutTarget)
{
    // Relative affectors read the start value from the target
    d_zeroToOne->getAffectorAtIndex(0)->setApplicationMethod(CEGUI::Affector::ApplicationMethod::ApplyRelative);
    CEGUI::AnimationInstance* instance = CEGUI::AnimationManager::getSingleton().instantiateAnimation(d_zeroToOne);
    instance->start(false);
    instance->step(0.5f);
    BOOST_TEST(instance->isRunning());

    CEGUI::AnimationManager::getSingleton().destroyAnimationInstance(instance);
}

BOOST_AUTO_TEST_CASE(RemovedTargetDoesNotStart)
{
    d_zeroToOne->setAutoStart(true);
    CEGUI::AnimationInstance* instance = CEGUI::AnimationManager::getSingleton().instantiateAnimation(d_zeroToOne);
    instance->setTarget(nullptr);
    BOOST_TEST(!instance->isRunning());

    CEGUI::AnimationManager::getSingleton().destroyAnimationInstance(instance);
}

BOOST_AUTO_TEST_CASE(DurationSetToZeroWhileRunning)
{
    for (const auto mode : {CEGUI::Animation::ReplayMode::Loop, CEGUI::Animation::ReplayMode::Bounce})
    {
        CEGUI::AnimationInstance* instance = CEGUI::AnimationManager::getSingleton().instantiateAnimation(d_zeroToOne);
        d_zeroToOne->setReplayMode(mode);
        d_zeroToOne->setDuration(1.0f);
        instance->start(false);
        d_zeroToOne->setDuration(0.0f);
        instance->step(0.5f);
        BOOST_TEST(!instance->isRunning());

        CEGUI::AnimationManager::getSingleton().destroyAnimationInstance(instance);
    }
}

BOOST_AUTO_TEST_CASE(InfiniteStepThrows)
{
    CEGUI::AnimationInstance* instance = CEGUI::AnimationManager::getSingleton().instantiateAnimation(d_zeroToOne);
    d_zeroToOne->setReplayMode(CEGUI::Animation::ReplayMode::Loop);
    instance->start(false);
    BOOST_CHECK_THROW(instance->step(std::numeric_limits<float>::infinity()), CEGUI::InvalidRequestException);
    BOOST_CHECK_THROW(instance->step(std::numeric_limits<float>::quiet_NaN()), CEGUI::InvalidRequestException);

    CEGUI::AnimationManager::getSingleton().destroyAnimationInstance(instance);
}

BOOST_DATA_TEST_CASE(ProgressionsStartAt0AndEndAt1, bdata::xrange(static_cast<int>(CEGUI::KeyFrame::Progression::BounceOut) + 1), index)
{
    using CEGUI::KeyFrame;
    const auto progression = static_cast<KeyFrame::Progression>(index);

    BOOST_TEST(KeyFrame::ease(progression, 0.0f) == 0.0f);
    BOOST_TEST(KeyFrame::ease(progression, 1.0f) == 1.0f);
    BOOST_TEST(KeyFrame::ease(progression, -1.0f) == 0.0f);
    BOOST_TEST(KeyFrame::ease(progression, 2.0f) == 1.0f);

    BOOST_TEST((KeyFrame::progressionFromString(KeyFrame::progressionToString(progression)) == progression));
}

BOOST_AUTO_TEST_CASE(Progressions)
{
    using CEGUI::KeyFrame;
    using Progression = KeyFrame::Progression;

    BOOST_TEST(KeyFrame::ease(Progression::QuadraticAccelerating, 0.5f) == 0.25f, tt::tolerance(0.0001f));
    BOOST_TEST(KeyFrame::ease(Progression::QuadraticOut, 0.5f) == 0.75f, tt::tolerance(0.0001f));
    BOOST_TEST(KeyFrame::ease(Progression::CubicInOut, 0.25f) == 0.0625f, tt::tolerance(0.0001f));
    BOOST_TEST(KeyFrame::ease(Progression::BackIn, 0.3f) < 0.0f);
    BOOST_TEST(KeyFrame::ease(Progression::BackOut, 0.7f) > 1.0f);

    BOOST_TEST(!KeyFrame::progressionFromString("unknown"));
}

BOOST_AUTO_TEST_CASE(DestroyKeyFrameOfAnotherAffector)
{
    CEGUI::Affector* const affector = d_zeroToOne->getAffectorAtIndex(0);
    CEGUI::Affector* const other = d_zeroToOne->createAffector("Alpha", "float");
    CEGUI::KeyFrame* const keyFrame = other->createKeyFrame(0.0f, "0");
    BOOST_CHECK_THROW(affector->destroyKeyFrame(keyFrame), CEGUI::InvalidRequestException);
    BOOST_TEST(affector->getNumKeyFrames() == 2u);
    other->destroyKeyFrame(keyFrame);
    BOOST_TEST(other->getNumKeyFrames() == 0u);
}

BOOST_AUTO_TEST_CASE(DestroyedWindowsReceiveNoEvents)
{
    CEGUI::WindowManager& windows = CEGUI::WindowManager::getSingleton();
    CEGUI::Window* const target = windows.createWindow("DefaultWindow");
    CEGUI::Window* const other = windows.createWindow("DefaultWindow");
    CEGUI::AnimationInstance* instance = CEGUI::AnimationManager::getSingleton().instantiateAnimation(d_zeroToOne);
    d_zeroToOne->setReplayMode(CEGUI::Animation::ReplayMode::Loop);
    instance->setTarget(target);
    instance->setEventSender(other);
    instance->setEventReceiver(other);
    instance->start(false);

    windows.destroyWindow(other);
    windows.cleanDeadPool();
    BOOST_TEST(!instance->getEventSender());
    BOOST_TEST(!instance->getEventReceiver());
    instance->step(1.5f);
    BOOST_TEST(instance->getPosition() == 0.5f, tt::tolerance(1e-6f));

    windows.destroyWindow(target);
}

BOOST_AUTO_TEST_CASE(RestartedBounceRunsForwards)
{
    auto& manager = CEGUI::AnimationManager::getSingleton();
    d_zeroToOne->setReplayMode(CEGUI::Animation::ReplayMode::Bounce);
    CEGUI::AnimationInstance* const instance = manager.instantiateAnimation(d_zeroToOne);
    int loopCount = 0;
    CEGUI::EventSet receiver;
    receiver.subscribeEvent(CEGUI::AnimationInstance::EventAnimationLooped, [&loopCount]() { ++loopCount; });
    instance->setEventReceiver(&receiver);

    instance->start(false);
    instance->step(1.2f); // on the way back
    BOOST_TEST(loopCount == 1);

    instance->start(false);
    instance->step(0.2f);
    BOOST_TEST(loopCount == 1);
    BOOST_TEST(instance->getPosition() == 0.2f, tt::tolerance(1e-5f));

    manager.destroyAnimationInstance(instance);
}

BOOST_AUTO_TEST_CASE(AnimationNamesAreUnique)
{
    CEGUI::AnimationManager& animations = CEGUI::AnimationManager::getSingleton();
    CEGUI::Animation* const animation = animations.createAnimation("Unique");
    BOOST_CHECK_THROW(animations.createAnimation("Unique"), CEGUI::AlreadyExistsException);
    animations.destroyAnimation(animation);
}

BOOST_AUTO_TEST_CASE(KeyFramesCanBeMovedAndDestroyed)
{
    CEGUI::AnimationManager& animations = CEGUI::AnimationManager::getSingleton();
    CEGUI::Animation* const animation = animations.createAnimation("MovedKeyFrames");
    CEGUI::Affector* const affector = animation->createAffector("Alpha", "float");
    CEGUI::KeyFrame* const first = affector->createKeyFrame(0.0f, "0");
    CEGUI::KeyFrame* const second = affector->createKeyFrame(1.0f, "1");

    affector->moveKeyFrameToPosition(first, 2.0f);
    BOOST_TEST(first->getPosition() == 2.0f);
    BOOST_TEST(affector->getKeyFrameAtPosition(2.0f) == first);
    BOOST_TEST(affector->getKeyFrameAtIndex(0) == second);
    BOOST_CHECK_THROW(affector->moveKeyFrameToPosition(first, 1.0f), CEGUI::InvalidRequestException);

    CEGUI::Affector* const other = animation->createAffector("Alpha", "float");
    BOOST_CHECK_THROW(other->moveKeyFrameToPosition(first, 3.0f), CEGUI::UnknownObjectException);
    BOOST_CHECK_THROW(other->destroyKeyFrame(first), CEGUI::InvalidRequestException);

    affector->destroyKeyFrame(first);
    BOOST_TEST(affector->getNumKeyFrames() == 1u);
    animation->destroyAffector(affector);
    BOOST_TEST(animation->getNumAffectors() == 1u);
    BOOST_TEST(animation->getAffectorAtIndex(0) == other);
    animations.destroyAnimation(animation);
}

BOOST_AUTO_TEST_SUITE_END()
