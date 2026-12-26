#include "FontLoaderVulkan.h"
#include "Logger/Logger.h"
#include "BGE_ASSERTS.h"
#include "BoronGui.h"

#if VULKAN == 1
#include "Vulkan/VulkanHelpers.h"

Borongui::FontLoaderVulkan::FontLoaderVulkan() {

}

Borongui::FontLoaderVulkan::~FontLoaderVulkan() {
    if (m_fontImage != VK_NULL_HANDLE) {
        vkDestroyImage(BoronGui::getBackend()->getBoronGuiNeeds().device.vkDevice, m_fontImage, nullptr);
        m_fontImage = VK_NULL_HANDLE;
    }

    if (m_fontDeviceMemory != VK_NULL_HANDLE) {
        vkFreeMemory(BoronGui::getBackend()->getBoronGuiNeeds().device.vkDevice, m_fontDeviceMemory, nullptr);
        m_fontDeviceMemory = VK_NULL_HANDLE;
    }

    if (m_sampler != VK_NULL_HANDLE) {
        vkDestroySampler(BoronGui::getBackend()->getBoronGuiNeeds().device.vkDevice, m_sampler, nullptr);
        m_sampler = VK_NULL_HANDLE;
    }

    if (m_fontImageView != VK_NULL_HANDLE) {
        vkDestroyImageView(BoronGui::getBackend()->getBoronGuiNeeds().device.vkDevice, m_fontImageView, nullptr);
        m_fontImageView = VK_NULL_HANDLE;
    }

    m_fontLoadingStruct = {};
}

bool Borongui::FontLoaderVulkan::ILoad(Borongui::FontLoadingStruct& p_fontLoadingStruct) {
	m_fontLoadingStruct = p_fontLoadingStruct;

	if (!CreateFontTexture()) {
		CreateError("Cannot load the font because CreateFontTexture() failed");
		return false;
	}

    CreateInfo("Font for Vulkan loaded succesfully");
	return true;
}

const VkImage& Borongui::FontLoaderVulkan::getFontImage() const {
    return m_fontImage;
}

const VkSampler& Borongui::FontLoaderVulkan::getSampler() const {
    return m_sampler;
}

const VkImageView& Borongui::FontLoaderVulkan::getImageView() const {
    return m_fontImageView;
}

const VkDeviceMemory& Borongui::FontLoaderVulkan::getFontDeviceMemory() const {
    return m_fontDeviceMemory;
}

bool Borongui::FontLoaderVulkan::CreateFontTexture() {
    const GPUVector2 atlasSize = m_fontLoadingStruct.font->getAtlasSize();

    VkImageCreateInfo info{};

    info.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    info.imageType = VK_IMAGE_TYPE_2D;
    info.format = VK_FORMAT_R8_UNORM;
    info.extent = { static_cast<uint32_t>(atlasSize.x), static_cast<uint32_t>(atlasSize.y), 1};
    info.mipLevels = 1;
    info.arrayLayers = 1;
    info.samples = VK_SAMPLE_COUNT_1_BIT;
    info.tiling = VK_IMAGE_TILING_OPTIMAL;
    info.usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    info.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;

    if (!BGE_ASSERT_VKRESULT(vkCreateImage(BoronGui::getBackend()->getBoronGuiNeeds().device.vkDevice, &info, nullptr, &m_fontImage), "Failed to create fontImage")) {
        CreateError("vkCreateImage failed");
        return false;
    }

    VkMemoryRequirements memoryRequirements{};
    vkGetImageMemoryRequirements(BoronGui::getBackend()->getBoronGuiNeeds().device.vkDevice, m_fontImage, &memoryRequirements);

    VkMemoryAllocateInfo allocationInfo{};

    allocationInfo.allocationSize = memoryRequirements.size;
    allocationInfo.memoryTypeIndex = FindMemoryType(memoryRequirements.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, BoronGui::getBackend()->getBoronGuiNeeds().vulkan.physicalDevice);
    allocationInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocationInfo.pNext = nullptr;

    if (!BGE_ASSERT_VKRESULT(vkAllocateMemory(BoronGui::getBackend()->getBoronGuiNeeds().device.vkDevice, &allocationInfo, nullptr, &m_fontDeviceMemory), "Failed to allocate memory for fontAtlasTexture")) {
        CreateError("vkAllocateMemory failed");
        return false;
    }
    
    if (!BGE_ASSERT_VKRESULT(vkBindImageMemory(BoronGui::getBackend()->getBoronGuiNeeds().device.vkDevice, m_fontImage, m_fontDeviceMemory, 0), "Failed to BindImageMemory")) {
        CreateError("vkBindImageMemory failed");
        return false;
    }

    VkBufferImageCopy copyRegion{};

    copyRegion.bufferOffset = 0;
    copyRegion.bufferRowLength = 0;
    copyRegion.bufferImageHeight = 0;

    copyRegion.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    copyRegion.imageSubresource.mipLevel = 0;
    copyRegion.imageSubresource.baseArrayLayer = 0;
    copyRegion.imageSubresource.layerCount = 1;

    copyRegion.imageOffset = { 0, 0, 0 };
    copyRegion.imageExtent = { static_cast<uint32_t>(atlasSize.x), static_cast<uint32_t>(atlasSize.y), 1 };
    
    VkDeviceSize bufferSize = m_fontLoadingStruct.font->getAtlasPixels().size();
    VkBuffer stagingBuffer{};
    VkDeviceMemory stagingBufferMemory{};

    if (!CreateBuffer(bufferSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, stagingBuffer, stagingBufferMemory, BoronGui::getBackend()->getBoronGuiNeeds().device.vkDevice, BoronGui::getBackend()->getBoronGuiNeeds().vulkan.physicalDevice)) {
        return false;
    }

    void* data{};
    if (!BGE_ASSERT_VKRESULT(vkMapMemory(BoronGui::getBackend()->getBoronGuiNeeds().device.vkDevice, stagingBufferMemory, 0, bufferSize, 0, &data), "Failed to map the staginBufferMemory")) {
        return false;
    }

    memcpy(data, m_fontLoadingStruct.font->getAtlasPixels().data(), static_cast<size_t>(bufferSize));
    vkUnmapMemory(BoronGui::getBackend()->getBoronGuiNeeds().device.vkDevice, stagingBufferMemory);
    
    VkCommandBuffer commandBuffer = BeginSingleTimeCommands(BoronGui::getBackend()->getBoronGuiNeeds().vulkan.commandPool, BoronGui::getBackend()->getBoronGuiNeeds().device.vkDevice);
    
    TransitionImageLayout(commandBuffer, VK_FORMAT_R8_UNORM, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, m_fontImage);
    
    vkCmdCopyBufferToImage(commandBuffer, stagingBuffer, m_fontImage, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &copyRegion);
    
    TransitionImageLayout(commandBuffer, VK_FORMAT_R8_UNORM, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, m_fontImage);

    EndSingleTimeCommands(commandBuffer, BoronGui::getBackend()->getBoronGuiNeeds().vulkan.graphicsQueue, BoronGui::getBackend()->getBoronGuiNeeds().device.vkDevice, BoronGui::getBackend()->getBoronGuiNeeds().vulkan.commandPool);
    
    VkSamplerCreateInfo samplerInfo{};

    samplerInfo.minLod = 0;
    samplerInfo.maxLod = VK_LOD_CLAMP_NONE;
    samplerInfo.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    samplerInfo.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    samplerInfo.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    samplerInfo.anisotropyEnable = false;
    samplerInfo.borderColor = VK_BORDER_COLOR_FLOAT_TRANSPARENT_BLACK;
    samplerInfo.compareEnable = false;
    samplerInfo.compareOp = VK_COMPARE_OP_NEVER;
    samplerInfo.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
    samplerInfo.magFilter = VK_FILTER_LINEAR;
    samplerInfo.minFilter = VK_FILTER_LINEAR;
    samplerInfo.unnormalizedCoordinates = VK_FALSE;

    if (!BGE_ASSERT_VKRESULT(vkCreateSampler(BoronGui::getBackend()->getBoronGuiNeeds().device.vkDevice, &samplerInfo, nullptr, &m_sampler), "Failed to create sampler")) {
        return false;
    }

    VkImageViewCreateInfo imageCreateInfo{};

    imageCreateInfo.components.r = VK_COMPONENT_SWIZZLE_IDENTITY;
    imageCreateInfo.components.g = VK_COMPONENT_SWIZZLE_IDENTITY;
    imageCreateInfo.components.b = VK_COMPONENT_SWIZZLE_IDENTITY;
    imageCreateInfo.components.a = VK_COMPONENT_SWIZZLE_IDENTITY;

    imageCreateInfo.flags = 0;
    imageCreateInfo.format = VK_FORMAT_R8_UNORM;
    imageCreateInfo.image = m_fontImage;
    imageCreateInfo.pNext = nullptr;
    imageCreateInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;

    imageCreateInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    imageCreateInfo.subresourceRange.baseMipLevel = 0;
    imageCreateInfo.subresourceRange.levelCount = 1;
    imageCreateInfo.subresourceRange.baseArrayLayer = 0;
    imageCreateInfo.subresourceRange.layerCount = 1;

    imageCreateInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;

    if (!BGE_ASSERT_VKRESULT(vkCreateImageView(BoronGui::getBackend()->getBoronGuiNeeds().device.vkDevice, &imageCreateInfo, nullptr, &m_fontImageView), "Failed to create m_fontImageView")) {
        return false;
    }

    vkDestroyBuffer(BoronGui::getBackend()->getBoronGuiNeeds().device.vkDevice, stagingBuffer, nullptr);
    vkFreeMemory(BoronGui::getBackend()->getBoronGuiNeeds().device.vkDevice, stagingBufferMemory, nullptr);

	return true;
}
#endif