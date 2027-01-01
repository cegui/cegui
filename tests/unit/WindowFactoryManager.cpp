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

#include "CEGUI/Exceptions.h"
#include "CEGUI/WindowFactoryManager.h"
#include "CEGUI/WindowManager.h"

#include <boost/test/unit_test.hpp>

using namespace CEGUI;

BOOST_AUTO_TEST_SUITE(WindowFactoryManagerTests)

BOOST_AUTO_TEST_CASE(CyclicAliasThrows)
{
    WindowFactoryManager& manager = WindowFactoryManager::getSingleton();
    manager.addWindowTypeAlias("CycleTest/A", "CycleTest/B");
    manager.addWindowTypeAlias("CycleTest/B", "CycleTest/A");
    BOOST_CHECK_THROW(WindowManager::getSingleton().createWindow("CycleTest/A"), InvalidRequestException);
    manager.removeWindowTypeAlias("CycleTest/A", "CycleTest/B");
    manager.removeWindowTypeAlias("CycleTest/B", "CycleTest/A");
}

BOOST_AUTO_TEST_CASE(CyclicFalagardMappingThrows)
{
    WindowFactoryManager& manager = WindowFactoryManager::getSingleton();
    manager.addFalagardWindowMapping("CycleTest/A", "CycleTest/B", "TaharezLook/Label", "Core/Default");
    manager.addFalagardWindowMapping("CycleTest/B", "CycleTest/A", "TaharezLook/Label", "Core/Default");
    BOOST_CHECK_THROW(manager.getFactory("CycleTest/A"), InvalidRequestException);
    manager.removeFalagardWindowMapping("CycleTest/A");
    manager.removeFalagardWindowMapping("CycleTest/B");
}

BOOST_AUTO_TEST_CASE(AliasOfMappedTypeIsResolved)
{
    WindowFactoryManager& manager = WindowFactoryManager::getSingleton();
    manager.addWindowTypeAlias("CycleTest/Alias", "TaharezLook/Button");
    BOOST_TEST(manager.getFactory("CycleTest/Alias") == manager.getFactory("CEGUI/PushButton"));
    manager.removeWindowTypeAlias("CycleTest/Alias", "TaharezLook/Button");
    BOOST_CHECK_THROW(manager.getFactory("CycleTest/Alias"), UnknownObjectException);
}

BOOST_AUTO_TEST_CASE(TypeWithoutFactoryIsNotPresent)
{
    WindowFactoryManager& manager = WindowFactoryManager::getSingleton();
    manager.addFalagardWindowMapping("PresentTest/Mapped", "PresentTest/Unknown", "TaharezLook/Label", "Core/Default");
    manager.addWindowTypeAlias("PresentTest/Alias", "TaharezLook/Button");
    BOOST_TEST(!manager.isFactoryPresent("PresentTest/Mapped"));
    BOOST_TEST(!manager.isFactoryPresent("PresentTest/Unknown"));
    BOOST_TEST(manager.isFactoryPresent("PresentTest/Alias"));
    BOOST_TEST(manager.isFactoryPresent("DefaultWindow"));
    manager.removeWindowTypeAlias("PresentTest/Alias", "TaharezLook/Button");
    manager.removeFalagardWindowMapping("PresentTest/Mapped");
}

BOOST_AUTO_TEST_CASE(CyclicMappingIsNotPresent)
{
    WindowFactoryManager& manager = WindowFactoryManager::getSingleton();
    manager.addFalagardWindowMapping("CycleTest/A", "CycleTest/B", "TaharezLook/Label", "Core/Default");
    manager.addFalagardWindowMapping("CycleTest/B", "CycleTest/A", "TaharezLook/Label", "Core/Default");
    BOOST_TEST(!manager.isFactoryPresent("CycleTest/A"));
    manager.removeFalagardWindowMapping("CycleTest/A");
    manager.removeFalagardWindowMapping("CycleTest/B");
}

BOOST_AUTO_TEST_SUITE_END()
