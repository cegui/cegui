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

#include <CEGUI/CEGUI.h>
#include <CEGUI/RendererModules/OpenGL/GL3Renderer.h>

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include "sdl_scancode_to_dinput_mappings.h"

#include <iostream>

static SDL_Window* window = nullptr;
static SDL_GLContext context = nullptr;
static CEGUI::GUIContext* guiContext = nullptr;

CEGUI::Key::Scan toCEGUIKey(SDL_Scancode key)
{
    using CEGUI::Key;

    // The scancodes up to this one are the same as in SDL2
    if (key <= SDL_SCANCODE_MODE)
        return static_cast<Key::Scan>(scanCodeToKeyNum[key]);

    switch (key)
    {
    case SDL_SCANCODE_SLEEP:                return Key::Scan::Sleep;
    case SDL_SCANCODE_WAKE:                 return Key::Scan::Wake;
    case SDL_SCANCODE_MEDIA_NEXT_TRACK:     return Key::Scan::NextTrack;
    case SDL_SCANCODE_MEDIA_PREVIOUS_TRACK: return Key::Scan::PrevTrack;
    case SDL_SCANCODE_MEDIA_STOP:           return Key::Scan::MediaStop;
    case SDL_SCANCODE_MEDIA_PLAY_PAUSE:     return Key::Scan::PlayPause;
    case SDL_SCANCODE_MEDIA_SELECT:         return Key::Scan::MediaSelect;
    case SDL_SCANCODE_AC_SEARCH:            return Key::Scan::WebSearch;
    case SDL_SCANCODE_AC_HOME:              return Key::Scan::WebHome;
    case SDL_SCANCODE_AC_BACK:              return Key::Scan::WebBack;
    case SDL_SCANCODE_AC_FORWARD:           return Key::Scan::WebForward;
    case SDL_SCANCODE_AC_STOP:              return Key::Scan::WebStop;
    case SDL_SCANCODE_AC_REFRESH:           return Key::Scan::WebRefresh;
    case SDL_SCANCODE_AC_BOOKMARKS:         return Key::Scan::WebFavorites;
    default:                                return Key::Scan::Unknown;
    }
}

CEGUI::MouseButton toCEGUIMouseButton(Uint8 button)
{
    using CEGUI::MouseButton;

    switch (button)
    {
    case SDL_BUTTON_LEFT:   return MouseButton::Left;
    case SDL_BUTTON_MIDDLE: return MouseButton::Middle;
    case SDL_BUTTON_RIGHT:  return MouseButton::Right;
    case SDL_BUTTON_X1:     return MouseButton::X1;
    case SDL_BUTTON_X2:     return MouseButton::X2;
    default:                return MouseButton::Invalid;
    }
}

void injectUTF8Text(const char* text)
{
    while (const Uint32 codePoint = SDL_StepUTF8(&text, nullptr))
        guiContext->injectChar(codePoint);
}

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

void initCEGUI()
{
    using namespace CEGUI;

    int width = 0;
    int height = 0;
    SDL_GetWindowSizeInPixels(window, &width, &height);

    OpenGL3Renderer& renderer = OpenGL3Renderer::create(
        Sizef(static_cast<float>(width), static_cast<float>(height)));
    System::create(renderer);
    guiContext = &System::getSingleton().createGUIContext(renderer.getDefaultRenderTarget());
    guiContext->initDefaultInputSemantics();

    // setup resource directories
    DefaultResourceProvider* rp = static_cast<DefaultResourceProvider*>(System::getSingleton().getResourceProvider());
    rp->setResourceGroupDirectory("schemes", "datafiles/schemes/");
    rp->setResourceGroupDirectory("imagesets", "datafiles/imagesets/");
    rp->setResourceGroupDirectory("fonts", "datafiles/fonts/");
    rp->setResourceGroupDirectory("layouts", "datafiles/layouts/");
    rp->setResourceGroupDirectory("looknfeels", "datafiles/looknfeel/");
    rp->setResourceGroupDirectory("lua_scripts", "datafiles/lua_scripts/");
    rp->setResourceGroupDirectory("schemas", "datafiles/xml_schemas/");

    // set default resource groups
    ImageManager::setImagesetDefaultResourceGroup("imagesets");
    Font::setDefaultResourceGroup("fonts");
    Scheme::setDefaultResourceGroup("schemes");
    WidgetLookManager::setDefaultResourceGroup("looknfeels");
    WindowManager::setDefaultResourceGroup("layouts");
    ScriptModule::setDefaultResourceGroup("lua_scripts");

    XMLParser* parser = System::getSingleton().getXMLParser();
    if (parser->isPropertyPresent("SchemaDefaultResourceGroup"))
        parser->setProperty("SchemaDefaultResourceGroup", "schemas");

    // load TaharezLook scheme and DejaVuSans-10 font
    SchemeManager::getSingleton().createFromFile("TaharezLook.scheme", "schemes");
    FontManager::getSingleton().createFromFile("DejaVuSans-10.font");

    // set default font and cursor image and tooltip type
    guiContext->setDefaultFont("DejaVuSans-10");
    guiContext->setDefaultCursorImage(&ImageManager::getSingleton().get("TaharezLook/MouseArrow"));
    guiContext->setDefaultTooltipType("TaharezLook/Tooltip");
}

void initWindows()
{
    using namespace CEGUI;

    /////////////////////////////////////////////////////////////
    // Add your gui initialisation code in here.
    // You can use the following code as an inspiration for
    // creating your own windows.
    // But you should preferably use layout loading because you won't
    // have to recompile everytime you change the layout.
    /////////////////////////////////////////////////////////////

    guiContext->setRootWindow(WindowManager::getSingleton().loadLayoutFromFile("application_templates.layout"));
}

// Returns false if the application should quit
bool handleEvent(const SDL_Event& event)
{
    switch (event.type)
    {
    case SDL_EVENT_QUIT:
        return false;

    case SDL_EVENT_MOUSE_MOTION:
        guiContext->injectMousePosition(event.motion.x, event.motion.y);
        break;

    case SDL_EVENT_MOUSE_BUTTON_DOWN:
        guiContext->injectMouseButtonDown(toCEGUIMouseButton(event.button.button));
        break;

    case SDL_EVENT_MOUSE_BUTTON_UP:
        guiContext->injectMouseButtonUp(toCEGUIMouseButton(event.button.button));
        break;

    case SDL_EVENT_MOUSE_WHEEL:
        guiContext->injectMouseWheelChange(event.wheel.y);
        break;

    case SDL_EVENT_KEY_DOWN:
        guiContext->injectKeyDown(toCEGUIKey(event.key.scancode));
        break;

    case SDL_EVENT_KEY_UP:
        guiContext->injectKeyUp(toCEGUIKey(event.key.scancode));
        break;

    case SDL_EVENT_TEXT_INPUT:
        injectUTF8Text(event.text.text);
        break;

    case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
        CEGUI::System::getSingleton().notifyDisplaySizeChanged(CEGUI::Sizef(
            static_cast<float>(event.window.data1), static_cast<float>(event.window.data2)));
        break;

    case SDL_EVENT_WINDOW_MOUSE_LEAVE:
        guiContext->injectMouseLeaves();
        break;

    default:
        break;
    }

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

    initCEGUI();
    initWindows();
    runMainLoop();
    cleanUp();

    return 0;
}
