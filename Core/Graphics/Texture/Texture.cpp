#include "Texture.h"

#include <iostream>
#include <vector>
#include <filesystem>
#include <Libs/STBIcons/stb_image.h>
#include <stdexcept>

#include "BGE_ASSERTS.h"
#include "IRenderer.h"

#include "BoronPlatform.h"

#ifdef BGE_WIN 
#include "Graphics/Dx11/Dx11Renderer.h"
#include <wincodec.h>
#include <combaseapi.h>
#endif

#include "Vulkan/VulkanHelpers.h"

#include "VulkanRender.h"

namespace fs = std::filesystem;

const int& Texture::getWidth() const {
    return m_width;
}

const int& Texture::getHeight() const {
    return m_height;
}

bool Texture::LoadVK(const fs::path& path, IRenderer& renderer) {
    VulkanRender* vulkan = dynamic_cast<VulkanRender*>(&renderer);

    VkDevice device = vulkan->getDevice();

    VkPhysicalDevice physicalDevice = vulkan->getPhysicalDevice();
    BGE_VK_ASSERT(device, "Device Can't Be VK_NULL_HANDLE");
    if (!fs::exists(path)) {
        CreateError("Texture Doesn't Exist! Path: " / path);
        return false;
    }

    int texWidth, texHeight, texChannels;

    stbi_set_flip_vertically_on_load(true);

    stbi_uc* pixels = stbi_load(path.string().c_str(), &texWidth, &texHeight, &texChannels, STBI_rgb_alpha);

    if (!pixels) {
        CreateError("Failed to load texture file: " / path);
        return false;
    }

    if (texWidth <= 0 || texHeight <= 0) {
        CreateError("Invalid texture dimensions!");
        stbi_image_free(pixels);
        return false;
    }

    m_width = texWidth;
    m_height = texHeight;

    VkDeviceSize imageSize = texWidth * texHeight * 4;

    VkBuffer stagingBuffer;
    VkDeviceMemory stagingMemory;

    CreateBuffer(
        imageSize,
        VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
        stagingBuffer,
        stagingMemory,
        device,
        physicalDevice
    );

    void* data = nullptr;

    BGE_ASSERT_VKRESULT(vkMapMemory(device, stagingMemory, 0, imageSize, 0, &data), "Failed to map staging memory!");

    memcpy(data, pixels, static_cast<size_t>(imageSize));
    vkUnmapMemory(device, stagingMemory);

    stbi_image_free(pixels);

    CreateImage(
        device, physicalDevice,
        texWidth, texHeight,
        m_format,
        VK_IMAGE_TILING_OPTIMAL,
        VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
        VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT
    );

    VkCommandPool commandPool = vulkan->getCommandPool();
    VkQueue graphicsQueue = vulkan->getGraphicsQueue();

    VkCommandBuffer commandBuffer = BeginSingleTimeCommands(commandPool,device);

    TransitionImageLayout(commandBuffer, m_format,VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, m_image);

    CopyBufferToImage(commandBuffer, stagingBuffer, texWidth, texHeight);

    TransitionImageLayout(commandBuffer, m_format,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, m_image);

    EndSingleTimeCommands(commandBuffer,graphicsQueue,device,commandPool);

    vkDestroyBuffer(device, stagingBuffer, nullptr);
    vkFreeMemory(device, stagingMemory, nullptr);

    VkImageViewCreateInfo viewInfo{};
    viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    viewInfo.image = m_image;
    viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
    viewInfo.format = m_format;
    viewInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    viewInfo.subresourceRange.baseMipLevel = 0;
    viewInfo.subresourceRange.levelCount = 1;
    viewInfo.subresourceRange.baseArrayLayer = 0;
    viewInfo.subresourceRange.layerCount = 1;

    BGE_ASSERT_VKRESULT(vkCreateImageView(device, &viewInfo, nullptr, &m_imageView), "Failed to create image view!");

    VkSamplerCreateInfo samplerInfo{};
    samplerInfo.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
    samplerInfo.magFilter = VK_FILTER_LINEAR;
    samplerInfo.minFilter = VK_FILTER_LINEAR;
    samplerInfo.addressModeU = VK_SAMPLER_ADDRESS_MODE_REPEAT;
    samplerInfo.addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT;
    samplerInfo.addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT;
    samplerInfo.anisotropyEnable = VK_TRUE;
    samplerInfo.maxAnisotropy = 16.0f;
    samplerInfo.borderColor = VK_BORDER_COLOR_INT_OPAQUE_BLACK;
    samplerInfo.unnormalizedCoordinates = VK_FALSE;
    samplerInfo.compareEnable = VK_FALSE;
    samplerInfo.compareOp = VK_COMPARE_OP_ALWAYS;
    samplerInfo.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;

    BGE_ASSERT_VKRESULT(vkCreateSampler(device, &samplerInfo, nullptr, &m_sampler), "Failed to create sampler!");

    m_loaded = true;

    return true;
}

void Texture::CreateImage(
    VkDevice p_device,
    VkPhysicalDevice p_physicalDevice,
    const uint32_t& p_width,
    const uint32_t& p_height,
    VkFormat p_format,
    VkImageTiling p_tiling,
    VkImageUsageFlags p_usage,
    VkMemoryPropertyFlags p_properties)
{
    if (p_width <= 0 || p_height <= 0) {
        CreateWarning("p_width or p_height cannot be <= 0 on CreateImage");
        return;
    }

    VkImageCreateInfo imageInfo{};

    imageInfo.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    imageInfo.imageType = VK_IMAGE_TYPE_2D;
    imageInfo.extent.width = p_width;
    imageInfo.extent.height = p_height;
    imageInfo.extent.depth = 1;
    imageInfo.mipLevels = 1;
    imageInfo.arrayLayers = 1;
    imageInfo.format = p_format;
    imageInfo.tiling = p_tiling;
    imageInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    imageInfo.usage = p_usage;
    imageInfo.samples = VK_SAMPLE_COUNT_1_BIT;
    imageInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

    if (!BGE_ASSERT_VKRESULT(vkCreateImage(p_device, &imageInfo, nullptr, &m_image), "vkCreateImage failed")) {
        return;
    }


    VkMemoryRequirements memRequirements{};
    vkGetImageMemoryRequirements(p_device, m_image, &memRequirements);

    uint32_t memoryTypeIndex{};
    memoryTypeIndex = FindMemoryType(memRequirements.memoryTypeBits, p_properties, p_physicalDevice);

    VkMemoryAllocateInfo allocInfo{};

    allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocInfo.allocationSize = memRequirements.size;
    allocInfo.memoryTypeIndex = memoryTypeIndex;

    if (!BGE_ASSERT_VKRESULT(vkAllocateMemory(p_device, &allocInfo, nullptr, &m_imageMemory), "vkAllocateMemory failed")) {
        return;
    }

    if (!BGE_ASSERT_VKRESULT(vkBindImageMemory(p_device, m_image, m_imageMemory, 0), "vkBindImageMemory failed")) {
        return;
    }
}

void Texture::CopyBufferToImage(VkCommandBuffer p_commandBuffer, VkBuffer p_buffer, const uint32_t& p_width, const uint32_t& p_height) {
    if (p_width <= 0 || p_height <= 0) {
        CreateWarning("p_width or p_height cannot be <= 0 on CopyBufferToImage");
        return;
    }

    VkBufferImageCopy region{};

    region.bufferOffset = 0;
    region.bufferRowLength = 0;
    region.bufferImageHeight = 0;
    region.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    region.imageSubresource.mipLevel = 0;
    region.imageSubresource.baseArrayLayer = 0;
    region.imageSubresource.layerCount = 1;
    region.imageOffset = { 0, 0, 0 };
    region.imageExtent = { p_width, p_height, 1 };

    vkCmdCopyBufferToImage(p_commandBuffer, p_buffer, m_image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);
}

void Texture::Cleanup(VkDevice device) {
    if (!m_loaded) {
        return;
    }

    if (m_sampler != VK_NULL_HANDLE) {
        vkDestroySampler(device, m_sampler, nullptr);
        m_sampler = VK_NULL_HANDLE;
    }

    if (m_imageView != VK_NULL_HANDLE) {
        vkDestroyImageView(device, m_imageView, nullptr);
        m_imageView = VK_NULL_HANDLE;
    }

    if (m_image != VK_NULL_HANDLE) {
        vkDestroyImage(device, m_image, nullptr);
        m_image = VK_NULL_HANDLE;
    }

    if (m_imageMemory != VK_NULL_HANDLE) {
        vkFreeMemory(device, m_imageMemory, nullptr);
        m_imageMemory = VK_NULL_HANDLE;
    }

    if (m_framebuffer != VK_NULL_HANDLE) {
        vkDestroyFramebuffer(device, m_framebuffer, nullptr);
        m_framebuffer = VK_NULL_HANDLE;
    }

    m_loaded = false;
}

void Texture::CreateRenderTarget(
    VkDevice p_device,
    VkPhysicalDevice p_physicalDevice,
    const uint32_t& p_width,
    const uint32_t& p_height,
    VkRenderPass p_renderPass)
{
    if (p_width <= 0 || p_height <= 0) {
        CreateWarning("p_width or p_height cannot be <= 0");
        return;
    }

    m_renderPass = p_renderPass;
    m_width = p_width;
    m_height = p_height;

    CreateImage(
        p_device,
        p_physicalDevice,
        p_width,
        p_height,
        VK_FORMAT_R8G8B8A8_UNORM,
        VK_IMAGE_TILING_OPTIMAL,
        VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT |
        VK_IMAGE_USAGE_SAMPLED_BIT |
        VK_IMAGE_USAGE_TRANSFER_SRC_BIT |
        VK_IMAGE_USAGE_TRANSFER_DST_BIT,
        VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT
    );

    VkImageViewCreateInfo view{};

    view.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    view.image = m_image;
    view.viewType = VK_IMAGE_VIEW_TYPE_2D;
    view.format = VK_FORMAT_R8G8B8A8_UNORM;
    view.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    view.subresourceRange.levelCount = 1;
    view.subresourceRange.layerCount = 1;

    vkCreateImageView(p_device, &view, nullptr, &m_imageView);

    VkSamplerCreateInfo sampler{};

    sampler.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
    sampler.magFilter = VK_FILTER_LINEAR;
    sampler.minFilter = VK_FILTER_LINEAR;
    sampler.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
    sampler.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    sampler.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    sampler.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;

    if (!BGE_ASSERT_VKRESULT(vkCreateSampler(p_device, &sampler, nullptr, &m_sampler), "Failed to create sampler")) {
        return;
    }

    VkFramebufferCreateInfo framebufferInfo{};

    framebufferInfo.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
    framebufferInfo.renderPass = m_renderPass;
    framebufferInfo.attachmentCount = 1;
    framebufferInfo.pAttachments = &m_imageView;
    framebufferInfo.width = p_width;
    framebufferInfo.height = p_height;
    framebufferInfo.layers = 1;

    if (!BGE_ASSERT_VKRESULT(vkCreateFramebuffer(p_device, &framebufferInfo, nullptr, &m_framebuffer), "Failed to create viewport framebuffer")) {
        return;
    }

    m_loaded = true;
}

void Texture::DestroyRenderTarget(VkDevice device) {
    if (!m_loaded) {
        CreateWarning("Cannot destroy renderTarget because m_loaded = false");
        return;
    }

    if (device == VK_NULL_HANDLE) {
        return;
    }

    if (m_sampler != VK_NULL_HANDLE) {
        vkDestroySampler(device, m_sampler, nullptr);
        m_sampler = VK_NULL_HANDLE;
    }

    if (m_imageView != VK_NULL_HANDLE) {
        vkDestroyImageView(device, m_imageView, nullptr);
        m_imageView = VK_NULL_HANDLE;
    }

    if (m_image != VK_NULL_HANDLE) {
        vkDestroyImage(device, m_image, nullptr);
        m_image = VK_NULL_HANDLE;
    }

    if (m_imageMemory != VK_NULL_HANDLE) {
        vkFreeMemory(device, m_imageMemory, nullptr);
        m_imageMemory = VK_NULL_HANDLE;
    }

    m_imGuiTexture = {};
}

void Texture::setLoaded(const bool& p_loaded) {
    m_loaded = p_loaded;
}

#ifdef BGE_WIN
const Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>& Texture::getTextureComPtr() const {
    return pTexture;
}

Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>& Texture::getTextureComPtr() {
    return pTexture;
}

void Texture::SetSRV(ID3D11ShaderResourceView* srv) {
    pTexture = srv;
    m_loaded = true;
}

ID3D11ShaderResourceView* Texture::Load(fs::path path, IRenderer& renderer) {
    if (path.empty()) {
        CreateError("Texture path is empty!");
        return nullptr;
    }

    auto* dx11 = dynamic_cast<Dx11Renderer*>(&renderer);

    if (!dx11->getDevice()) {
        CreateError("Device is null!");
        return nullptr;
    }

    if (!std::filesystem::exists(path)) {
        CreateError("Texture Doesnt Exist: " / path);
        return nullptr;
    }

    int width, height, channels;

    stbi_set_flip_vertically_on_load(true);

    unsigned char* data = stbi_load(
        path.string().c_str(),
        &width,
        &height,
        &channels,
        4
    );

    if (!data) {
        CreateError("stb_image failed to load: " / path);
        return nullptr;
    }

    D3D11_TEXTURE2D_DESC desc = {};

    desc.Width = width;
    desc.Height = height;
    desc.MipLevels = 1;
    desc.ArraySize = 1;
    desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    desc.SampleDesc.Count = 1;
    desc.Usage = D3D11_USAGE_DEFAULT;
    desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;

    D3D11_SUBRESOURCE_DATA initData = {};

    initData.pSysMem = data;
    initData.SysMemPitch = width * 4;

    ID3D11Texture2D* texture = nullptr;

    HRESULT hr = dx11->getDevice()->CreateTexture2D(
        &desc,
        &initData,
        &texture
    );

    if (FAILED(hr)) {
        CreateError("Failed to create texture");
        stbi_image_free(data);
        return nullptr;
    }

    ID3D11ShaderResourceView* srv = nullptr;

    hr = dx11->getDevice()->CreateShaderResourceView(texture, nullptr, &srv);

    texture->Release();
    stbi_image_free(data);

    if (FAILED(hr)) {
        CreateError("Failed to create SRV");
        return nullptr;
    }

    pTexture = srv;
    m_loaded = true;

    return srv;
}
#endif