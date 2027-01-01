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
#include "CEGUI/Exceptions.h"
#include "CEGUI/Scheme.h"
#include "CEGUI/SchemeManager.h"
#include "CEGUI/FontManager.h"
#include "CEGUI/ImageManager.h"
#include "CEGUI/WindowFactoryManager.h"
#include "TestContext.h"

#include <boost/test/unit_test.hpp>

using namespace CEGUI;

static const String SchemeSource(R"(<GUIScheme version="5" name="SchemeTest">
    <FalagardMapping windowType="SchemeTest/Label" targetType="DefaultWindow" renderer="Core/Default" lookNFeel="TaharezLook/Label" />
</GUIScheme>)");

struct SchemeFixture
{
    SchemeFixture() { SchemeManager::getSingleton().createFromString(SchemeSource); }
    ~SchemeFixture() { SchemeManager::getSingleton().destroy("SchemeTest"); }

    static bool isTypeMapped() { return WindowFactoryManager::getSingleton().isFalagardMappedType("SchemeTest/Label"); }
};

BOOST_FIXTURE_TEST_SUITE(SchemeTests, SchemeFixture)

BOOST_AUTO_TEST_CASE(LoadingAgainKeepsWindowTypes)
{
    BOOST_TEST_REQUIRE(isTypeMapped());

    SchemeManager::getSingleton().createFromString(SchemeSource, XmlResourceExistsAction::Return);
    BOOST_TEST(isTypeMapped());
}

BOOST_AUTO_TEST_CASE(RejectedDuplicateKeepsWindowTypes)
{
    BOOST_CHECK_THROW(SchemeManager::getSingleton().createFromString(SchemeSource, XmlResourceExistsAction::Throw), AlreadyExistsException);
    BOOST_TEST(isTypeMapped());
}

BOOST_AUTO_TEST_CASE(ReplacingKeepsWindowTypes)
{
    SchemeManager::getSingleton().createFromString(SchemeSource, XmlResourceExistsAction::Replace);
    BOOST_TEST(isTypeMapped());
}

BOOST_AUTO_TEST_CASE(DestroyingRemovesWindowTypes)
{
    SchemeManager::getSingleton().destroy("SchemeTest");
    BOOST_TEST(!isTypeMapped());
}

BOOST_AUTO_TEST_CASE(ProgressCallback)
{
    SchemeManager& manager = SchemeManager::getSingleton();
    manager.destroy("SchemeTest");
    manager.setAutoLoadResources(false);
    Scheme& scheme = manager.createFromString(SchemeSource);
    manager.setAutoLoadResources(true);
    BOOST_TEST_REQUIRE(!isTypeMapped());

    std::vector<String> stages;
    scheme.loadResources([&stages](const String& stage)
    {
        BOOST_TEST(!isTypeMapped());
        stages.push_back(stage);
    });
    BOOST_TEST(stages == std::vector<String>({"XML imagesets", "Image file imagesets", "Fonts", "LookNFeels",
        "Window renderer factories", "Window factories", "Window type aliases", "Falagard mappings"}), boost::test_tools::per_element());
    BOOST_TEST(isTypeMapped());
}

BOOST_AUTO_TEST_SUITE_END()

BOOST_AUTO_TEST_SUITE(DamagedSchemeTests)

BOOST_AUTO_TEST_CASE(ElementsInTheWrongPlaceAreRejected)
{
    const String scheme = "<GUIScheme name=\"Damaged\" version=\"5\">";
    for (const String& source : {
        String("<Imageset filename=\"a\" />"),
        String("<WindowAlias alias=\"a\" target=\"b\" />"),
        scheme + scheme + "</GUIScheme></GUIScheme>",
        scheme + "<WindowFactory name=\"a\" /></GUIScheme>",
        scheme + "<WindowRendererFactory name=\"a\" /></GUIScheme>" })
    {
        BOOST_CHECK_THROW(SchemeManager::getSingleton().createFromString(source), std::exception);
        BOOST_TEST(!SchemeManager::getSingleton().isDefined("Damaged"));
    }
}

BOOST_AUTO_TEST_SUITE_END()

BOOST_AUTO_TEST_SUITE(ResourceResetTests)

BOOST_AUTO_TEST_CASE(LoadAgainAfterReset)
{
    System& system = System::getSingleton();
    WindowManager& windows = WindowManager::getSingleton();
    TestContext context(Sizef(800.f, 600.f));

    for (int i = 0; i < 3; ++i)
    {
        SchemeManager::getSingleton().createFromFile("TaharezLook.scheme", "", XmlResourceExistsAction::Return);
        context.d_context.setDefaultCursorImage("TaharezLook/MouseArrow");
        context.d_context.setDefaultTooltipType("TaharezLook/Tooltip");
        Window* const root = windows.createWindow("TaharezLook/FrameWindow");
        root->createChild("TaharezLook/Button")->setUsingAutoRenderingSurface(true);
        root->setFont(FontManager::getSingleton().getRegisteredFonts().begin()->first);
        context.d_context.setRootWindow(root);
        context.d_context.setDefaultFont(FontManager::getSingleton().getRegisteredFonts().begin()->first);
        context.d_context.draw();

        system.resetUserResources();
        BOOST_TEST(!context.d_context.getRootWindow());
        BOOST_TEST(!context.d_context.getDefaultFont());
        BOOST_TEST(!context.d_context.getDefaultCursorImage());
        BOOST_TEST(FontManager::getSingleton().getRegisteredFonts().empty());
        BOOST_TEST(ImageManager::getSingleton().getImageCount() == 0u);
        BOOST_TEST(!SchemeManager::getSingleton().isDefined("TaharezLook"));
        BOOST_TEST(!WindowFactoryManager::getSingleton().isFactoryPresent("TaharezLook/Button"));
        BOOST_TEST(WindowFactoryManager::getSingleton().isFactoryPresent("DefaultWindow"));
        BOOST_TEST(!system.getRenderer()->isTextureDefined("TaharezLook"));
        context.d_context.draw();
    }
    SchemeManager::getSingleton().createFromFile("TaharezLook.scheme");
}

BOOST_AUTO_TEST_SUITE_END()
