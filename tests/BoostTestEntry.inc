/***********************************************************************
    created:    11/6/2011
    author:     Martin Preisler
 *************************************************************************/
/***************************************************************************
 *   Copyright (C) 2004 - 2011 Paul D Turner & The CEGUI Development Team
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

#define BOOST_TEST_MODULE CEGUITests

#ifdef CEGUI_BOOST_TEST_HEADER_ONLY
#   include <boost/test/included/unit_test.hpp>
#else
#   include <boost/test/unit_test.hpp>
#endif

#include "CEGUI/AnimationManager.h"
#include "CEGUI/DefaultResourceProvider.h"
#include "CEGUI/Exceptions.h"
#include "CEGUI/ImageManager.h"
#include "CEGUI/RendererModules/Null/Renderer.h"
#include "CEGUI/Scheme.h"
#include "CEGUI/SchemeManager.h"
#include "CEGUI/ScriptModule.h"
#include "CEGUI/System.h"
#include "CEGUI/WindowManager.h"
#include "CEGUI/XMLParser.h"
#include "CEGUI/falagard/WidgetLookManager.h"
#include "CEGUI/text/Font.h"

#include <cstdlib>
#include <iostream>
#include <string>

#ifdef __APPLE__
#   include <Carbon/Carbon.h>
#endif

#ifndef CEGUI_SAMPLE_DATAPATH
#   define CEGUI_SAMPLE_DATAPATH "../../datafiles"
#endif

//! Runs CEGUI with the null renderer and the TaharezLook skin during all tests.
class CEGUIInstanceFixture
{
public:
    CEGUIInstanceFixture()
    {
        std::cout << "Starting CEGUI with the null renderer" << std::endl; // BOOST_TEST_MESSAGE is not available here

        CEGUI::NullRenderer::bootstrapSystem();
        CEGUI::Exception::setStdErrEnabled(false); // tests cause exceptions on purpose

        setResourceDirectories();
        setDefaultResourceGroups();

        CEGUI::SchemeManager::getSingleton().createFromFile("TaharezLook.scheme");
    }

    ~CEGUIInstanceFixture()
    {
        CEGUI::NullRenderer::destroySystem();
    }

private:
    static std::string getDataPath()
    {
#ifdef __APPLE__
        char path[PATH_MAX] = "";
        const CFURLRef url = CFBundleCopyResourceURL(CFBundleGetMainBundle(), CFSTR("datafiles"), nullptr, nullptr);
        CFURLGetFileSystemRepresentation(url, true, reinterpret_cast<UInt8*>(path), PATH_MAX);
        CFRelease(url);
        return path;
#else
        const char* const path = std::getenv("CEGUI_SAMPLE_DATAPATH");
        return path ? path : CEGUI_SAMPLE_DATAPATH;
#endif
    }

    static void setResourceDirectories()
    {
        struct ResourceGroup
        {
            const char* d_name;
            const char* d_folder;
        };
        constexpr ResourceGroup groups[] =
        {
            { "animations", "animations" },
            { "fonts", "fonts" },
            { "imagesets", "imagesets" },
            { "layouts", "layouts" },
            { "looknfeels", "looknfeel" },
            { "lua_scripts", "lua_scripts" },
            { "schemas", "xml_schemas" },
            { "schemes", "schemes" },
        };

        auto& provider = static_cast<CEGUI::DefaultResourceProvider&>(*CEGUI::System::getSingleton().getResourceProvider());
        const std::string dataPath = getDataPath();
        for (const ResourceGroup& group : groups)
            provider.setResourceGroupDirectory(group.d_name, dataPath + "/" + group.d_folder + "/");
    }

    static void setDefaultResourceGroups()
    {
        CEGUI::AnimationManager::setDefaultResourceGroup("animations");
        CEGUI::Font::setDefaultResourceGroup("fonts");
        CEGUI::ImageManager::setImagesetDefaultResourceGroup("imagesets");
        CEGUI::Scheme::setDefaultResourceGroup("schemes");
        CEGUI::ScriptModule::setDefaultResourceGroup("lua_scripts");
        CEGUI::WidgetLookManager::setDefaultResourceGroup("looknfeels");
        CEGUI::WindowManager::setDefaultResourceGroup("layouts");

        CEGUI::XMLParser* const parser = CEGUI::System::getSingleton().getXMLParser();
        if (parser->isPropertyPresent("SchemaDefaultResourceGroup"))
            parser->setProperty("SchemaDefaultResourceGroup", "schemas");
    }
};

BOOST_GLOBAL_FIXTURE(CEGUIInstanceFixture);
