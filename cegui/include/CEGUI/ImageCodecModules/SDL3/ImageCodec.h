/***************************************************************************
 *   Copyright (C) 2004 - 2026 Paul D Turner & The CEGUI Development Team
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
#ifndef _SDL3_IMAGE_CODEC_H_
#define _SDL3_IMAGE_CODEC_H_

#include "CEGUI/ImageCodec.h"

#if (defined( __WIN32__ ) || defined( _WIN32 )) && !defined(CEGUI_STATIC)
#   ifdef CEGUISDL3IMAGECODEC_EXPORTS
#       define CEGUISDL3IMAGECODEC_API __declspec(dllexport)
#   else
#       define CEGUISDL3IMAGECODEC_API __declspec(dllimport)
#   endif
#else
#   define CEGUISDL3IMAGECODEC_API
#endif

namespace CEGUI
{

/*!
\brief
    Loads images with SDL3.

    PNG and BMP are supported by SDL 3.4 or newer itself. With the optional SDL3_image
    (CEGUI_USE_SDL3_IMAGE) also JPG and the other formats it was built with.
*/
class CEGUISDL3IMAGECODEC_API SDL3ImageCodec : public ImageCodec
{
public:
    SDL3ImageCodec();

    Texture* load(const RawDataContainer& data, Texture* result) override;
};

}

#endif
