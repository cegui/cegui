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
#include "CEGUI/ImageCodecModules/SDL3/ImageCodec.h"
#include "CEGUI/DataContainer.h"
#include "CEGUI/Logger.h"
#include "CEGUI/Sizef.h"
#include "CEGUI/Texture.h"

#include <SDL3/SDL_error.h>
#include <SDL3/SDL_iostream.h>
#include <SDL3/SDL_surface.h>
#ifdef CEGUI_USE_SDL3_IMAGE
#   include <SDL3_image/SDL_image.h>
#endif

#include <memory>

namespace CEGUI
{
using SurfacePtr = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>;

//----------------------------------------------------------------------------//
static Texture* logLoadError()
{
    Logger::getSingleton().logEvent(
        String("SDL3ImageCodec::load - Cannot load image: ") + SDL_GetError(), LoggingLevel::Error);
    return nullptr;
}

//----------------------------------------------------------------------------//
SDL3ImageCodec::SDL3ImageCodec()
    : ImageCodec("SDL3ImageCodec - Official SDL3 based image codec")
{
#ifdef CEGUI_USE_SDL3_IMAGE
    d_supportedFormat = "png bmp jpg jpeg gif tif tiff webp avif jxl qoi svg pcx pnm lbm xcf xpm xv";
#else
    d_supportedFormat = "png bmp";
#endif
}

//----------------------------------------------------------------------------//
Texture* SDL3ImageCodec::load(const RawDataContainer& data, Texture* result)
{
    SDL_IOStream* stream = SDL_IOFromConstMem(data.getDataPtr(), data.getSize());
    if (!stream)
        return logLoadError();

#ifdef CEGUI_USE_SDL3_IMAGE
    const SurfacePtr image(IMG_Load_IO(stream, true), &SDL_DestroySurface);
#else
    const SurfacePtr image(SDL_LoadSurface_IO(stream, true), &SDL_DestroySurface);
#endif
    if (!image)
        return logLoadError();

    // Palette, grayscale and RGB images as well. The rows have no padding with 4 bytes per pixel.
    const SurfacePtr rgba(SDL_ConvertSurface(image.get(), SDL_PIXELFORMAT_RGBA32), &SDL_DestroySurface);
    if (!rgba)
        return logLoadError();

    result->loadFromMemory(rgba->pixels,
        Sizef(static_cast<float>(rgba->w), static_cast<float>(rgba->h)), Texture::PixelFormat::Rgba);
    return result;
}

}
