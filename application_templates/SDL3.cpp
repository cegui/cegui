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

#include <CEGUI/RendererModules/OpenGL/GL3Renderer.h>

#include <SDL3/SDL_main.h>

#include "SDL3Common.h"

#include <iostream>

static SDL_Window* window = nullptr;
static SDL_GLContext context = nullptr;

bool initSDL()
{
    if (!SDL_Init(SDL_INIT_VIDEO))
    {
        std::cerr << "SDL could not be initialized: " << SDL_GetError() << std::endl;
        return false;
    }

    // The renderer needs OpenGL 3.2
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 2);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);

    window = SDL_CreateWindow("CEGUI + SDL3 window", 800, 600, SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
    if (!window)
    {
        std::cerr << "Could not create the window: " << SDL_GetError() << std::endl;
        return false;
    }

    context = SDL_GL_CreateContext(window);
    if (!context)
    {
        std::cerr << "Could not create the OpenGL context: " << SDL_GetError() << std::endl;
        return false;
    }

    SDL_GL_SetSwapInterval(1);

    // CEGUI draws the mouse cursor
    SDL_HideCursor();

    // SDL3 only sends text input events after this call
    SDL_StartTextInput(window);

    return true;
}

void runMainLoop()
{
    CEGUI::System& system = CEGUI::System::getSingleton();
    CEGUI::Renderer* renderer = system.getRenderer();

    glClearColor(0.f, 0.f, 0.f, 1.f);

    Uint64 lastTime = SDL_GetTicks();
    while (true)
    {
        SDL_Event event;
        while (SDL_PollEvent(&event))
        {
            if (!handleEvent(event))
                return;
        }

        // inject time pulses
        const Uint64 time = SDL_GetTicks();
        const float elapsed = static_cast<float>(time - lastTime) / 1000.f;
        lastTime = time;
        system.injectTimePulse(elapsed);
        guiContext->injectTimePulse(elapsed);

        // render gui
        glClear(GL_COLOR_BUFFER_BIT);
        renderer->beginRendering();
        system.renderAllGUIContexts();
        renderer->endRendering();

        SDL_GL_SwapWindow(window);
    }
}

void cleanUp()
{
    if (CEGUI::System* system = CEGUI::System::getSingletonPtr())
    {
        CEGUI::OpenGL3Renderer* renderer = static_cast<CEGUI::OpenGL3Renderer*>(system->getRenderer());
        CEGUI::System::destroy(); // destroys the GUI context as well
        CEGUI::OpenGL3Renderer::destroy(*renderer);
    }

    if (context)
        SDL_GL_DestroyContext(context);
    if (window)
        SDL_DestroyWindow(window);
    SDL_Quit();
}

int main(int /*argc*/, char* /*argv*/[])
{
    if (!initSDL())
    {
        cleanUp();
        return 1;
    }

    int width = 0;
    int height = 0;
    SDL_GetWindowSizeInPixels(window, &width, &height);
    initCEGUI(CEGUI::OpenGL3Renderer::create(CEGUI::Sizef(static_cast<float>(width), static_cast<float>(height))));
    initWindows();
    runMainLoop();
    cleanUp();

    return 0;
}
