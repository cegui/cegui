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
#ifndef CEGUI_UNIT_TEST_CONTEXT_H
#define CEGUI_UNIT_TEST_CONTEXT_H

#include "CEGUI/GUIContext.h"
#include "CEGUI/Renderer.h"
#include "CEGUI/System.h"
#include "CEGUI/Window.h"
#include "CEGUI/WindowManager.h"

struct TestContext
{
    explicit TestContext(const CEGUI::Sizef& displaySize) :
        d_context(CEGUI::System::getSingleton().createGUIContext(
            CEGUI::System::getSingleton().getRenderer()->getDefaultRenderTarget()))
    {
        d_context.initDefaultInputSemantics();
        CEGUI::System::getSingleton().notifyDisplaySizeChanged(displaySize);
    }

    ~TestContext()
    {
        CEGUI::Window* const root = d_context.getRootWindow();
        CEGUI::System::getSingleton().destroyGUIContext(d_context);
        if (root)
            CEGUI::WindowManager::getSingleton().destroyWindow(root);
        CEGUI::WindowManager::getSingleton().cleanDeadPool(); // models of the test are still alive here
    }

    TestContext(const TestContext&) = delete;
    TestContext& operator =(const TestContext&) = delete;

    CEGUI::GUIContext& d_context;
};

#endif
