/***************************************************************************
 *   Copyright (C) 2027 Florian Richter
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
#include "Texture.h"

#include "CEGUI/DataContainer.h"
#include "CEGUI/Exceptions.h"
#include "CEGUI/ImageCodec.h"
#include "CEGUI/ResourceProvider.h"
#include "CEGUI/System.h"

#include <algorithm>

namespace CEGUI
{

namespace
{
//----------------------------------------------------------------------------//
VkFormat toVulkanFormat(Texture::PixelFormat format)
{
    switch (format)
    {
    case Texture::PixelFormat::Rgba32F: return VK_FORMAT_R32G32B32A32_SFLOAT;
    case Texture::PixelFormat::Rg16UI: return VK_FORMAT_R16G16_UINT;
    default: return VulkanDevice::TargetFormat;
    }
}

}

//----------------------------------------------------------------------------//
VulkanTexture::~VulkanTexture()
{
    d_device.destroyLater(d_resources);
}

//----------------------------------------------------------------------------//
VkExtent2D VulkanTexture::toExtent(const Sizef& size)
{
    return { static_cast<uint32_t>(std::max(size.d_width, 0.f)), static_cast<uint32_t>(std::max(size.d_height, 0.f)) };
}

//----------------------------------------------------------------------------//
bool VulkanTexture::isPixelFormatSupported(const PixelFormat format) const
{
    return format == PixelFormat::Rgba || format == PixelFormat::Rgb || format == PixelFormat::Rgba32F || format == PixelFormat::Rg16UI;
}

//----------------------------------------------------------------------------//
void VulkanTexture::setResources(const VulkanResources& resources, const Sizef& size, PixelFormat format)
{
    d_device.destroyLater(d_resources);
    d_resources = resources;
    d_size = size;
    d_format = format;
    d_texelScaling.x = (size.d_width != 0.f) ? 1.f / size.d_width : 0.f;
    d_texelScaling.y = (size.d_height != 0.f) ? 1.f / size.d_height : 0.f;
}

//----------------------------------------------------------------------------//
void VulkanTexture::create(const Sizef& size, PixelFormat format, bool isTarget)
{
    const VkExtent2D extent = toExtent(size);
    const uint32_t maxSize = d_device.getMaxImageSize();
    if (extent.width > maxSize || extent.height > maxSize)
        throw RendererException("The texture " + d_name + " is larger than the graphics card supports.");

    // Vulkan has no empty images
    VulkanResources resources;
    if (extent.width != 0 && extent.height != 0)
        resources = d_device.createImage(toVulkanFormat(format), extent, isTarget);
    setResources(resources, Sizef(static_cast<float>(extent.width), static_cast<float>(extent.height)), format);
}

//----------------------------------------------------------------------------//
void VulkanTexture::setSize(const Sizef& size, bool isTarget)
{
    create(size, PixelFormat::Rgba, isTarget);
}

//----------------------------------------------------------------------------//
void VulkanTexture::setView(VkImageView view, const Sizef& size)
{
    setResources(d_device.createDescriptorSet(view, true), size, PixelFormat::Rgba);
}

//----------------------------------------------------------------------------//
void VulkanTexture::loadFromFile(const String& filename, const String& resourceGroup)
{
    System& system = System::getSingleton();
    RawDataContainer file;
    system.getResourceProvider()->loadRawDataContainer(filename, file, resourceGroup);
    const Texture* result = system.getImageCodec().load(file, this);
    system.getResourceProvider()->unloadRawDataContainer(file);

    if (!result)
        throw RendererException(system.getImageCodec().getIdentifierString() + " failed to load image '" + filename + "'.");
}

//----------------------------------------------------------------------------//
void VulkanTexture::loadFromMemory(const void* buffer, const Sizef& bufferSize, PixelFormat pixelFormat)
{
    if (!isPixelFormatSupported(pixelFormat))
        throw InvalidRequestException("Data was supplied in an unsupported pixel format.");

    create(bufferSize, pixelFormat, false);
    blitFromMemory(buffer, Rectf(glm::vec2(0.f, 0.f), d_size));
}

//----------------------------------------------------------------------------//
void VulkanTexture::blitFromMemory(const void* sourceData, const Rectf& area)
{
    if (area.empty())
        return;
    if (!d_resources.d_image)
        throw InvalidRequestException("The texture " + d_name + " is empty or belongs to the application.");
    if (area.left() < 0.f || area.top() < 0.f || area.right() > d_size.d_width || area.bottom() > d_size.d_height)
        throw InvalidRequestException("The area is outside of the texture " + d_name + ".");

    const VkRect2D target{ { static_cast<int32_t>(area.left()), static_cast<int32_t>(area.top()) }, toExtent(area.getSize()) };
    const size_t pixelCount = static_cast<size_t>(target.extent.width) * target.extent.height;
    if (d_format == PixelFormat::Rgb)
    {
        const auto* source = static_cast<const std::uint8_t*>(sourceData);
        std::vector<std::uint8_t> pixels(pixelCount * 4, 255);
        for (size_t i = 0; i < pixelCount; ++i)
            std::copy_n(source + i * 3, 3, pixels.data() + i * 4);
        d_device.writeImage(d_resources.d_image, target, pixels.data(), pixels.size());
    }
    else
        d_device.writeImage(d_resources.d_image, target, sourceData, pixelCount * (d_format == PixelFormat::Rgba32F ? 16 : 4));
}

//----------------------------------------------------------------------------//
void VulkanTexture::blitToMemory(void* targetData)
{
    if (!d_resources.d_image)
        throw InvalidRequestException("The texture " + d_name + " is empty or belongs to the application.");

    const VkExtent2D extent = getExtent();
    const size_t pixelCount = static_cast<size_t>(extent.width) * extent.height;
    if (d_format == PixelFormat::Rgb)
    {
        std::vector<std::uint8_t> pixels(pixelCount * 4);
        d_device.readImage(d_resources.d_image, extent, pixels.data(), pixels.size());
        for (size_t i = 0; i < pixelCount; ++i)
            std::copy_n(pixels.data() + i * 4, 3, static_cast<std::uint8_t*>(targetData) + i * 3);
    }
    else
        d_device.readImage(d_resources.d_image, extent, targetData, pixelCount * (d_format == PixelFormat::Rgba32F ? 16 : 4));
}

}
