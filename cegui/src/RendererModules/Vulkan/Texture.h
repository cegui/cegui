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
#ifndef _CEGUIVulkanTexture_h_
#define _CEGUIVulkanTexture_h_

#include "Device.h"

#include "CEGUI/Texture.h"

namespace CEGUI
{

class VulkanTexture : public Texture
{
public:
    //! Creates a texture that is empty until it gets a size or data.
    VulkanTexture(VulkanDevice& device, const String& name) : d_device(device), d_name(name) {}
    ~VulkanTexture() override;
    VulkanTexture(const VulkanTexture&) = delete;
    VulkanTexture& operator=(const VulkanTexture&) = delete;

    //! Replaces the texture by a transparent one, which can be a render target.
    void setSize(const Sizef& size, bool isTarget = false);
    //! Shows an image of the application.
    void setView(VkImageView view, const Sizef& size);

    //! Returns null if the texture is empty.
    VkDescriptorSet getDescriptorSet() const { return d_resources.d_descriptorSet; }
    //! Returns null if the texture is not a render target.
    VkFramebuffer getFramebuffer() const { return d_resources.d_framebuffer; }
    VkExtent2D getExtent() const { return toExtent(d_size); }

    const String& getName() const override { return d_name; }
    const Sizef& getSize() const override { return d_size; }
    const Sizef& getOriginalDataSize() const override { return d_size; }
    const glm::vec2& getTexelScaling() const override { return d_texelScaling; }
    void loadFromFile(const String& filename, const String& resourceGroup) override;
    void loadFromMemory(const void* buffer, const Sizef& bufferSize, PixelFormat pixelFormat) override;
    void blitFromMemory(const void* sourceData, const Rectf& area) override;
    void blitToMemory(void* targetData) override;
    bool isPixelFormatSupported(const PixelFormat format) const override;

private:
    static VkExtent2D toExtent(const Sizef& size);
    void create(const Sizef& size, PixelFormat format, bool isTarget);
    void setResources(const VulkanResources& resources, const Sizef& size, PixelFormat format);

    VulkanDevice& d_device;
    const String d_name;
    VulkanResources d_resources;
    Sizef d_size{ 0.f, 0.f };
    glm::vec2 d_texelScaling{ 0.f, 0.f };
    //! Format of the data of the caller, Rgb is stored with an alpha channel
    PixelFormat d_format = PixelFormat::Rgba;
};

}

#endif
