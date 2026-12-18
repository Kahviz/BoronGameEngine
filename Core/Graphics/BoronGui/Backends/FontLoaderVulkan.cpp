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
        vkDestroyImage(BoronGui::getBackend()->getBoronGuiNeeds().device, m_fontImage, nullptr);
        m_fontImage = VK_NULL_HANDLE;
    }

    if (m_fontDeviceMemory != VK_NULL_HANDLE) {
        vkFreeMemory(BoronGui::getBackend()->getBoronGuiNeeds().device, m_fontDeviceMemory, nullptr);
        m_fontDeviceMemory = VK_NULL_HANDLE;
    }

    if (m_sampler != VK_NULL_HANDLE) {
        vkDestroySampler(BoronGui::getBackend()->getBoronGuiNeeds().device, m_sampler, nullptr);
        m_sampler = VK_NULL_HANDLE;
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

const VkDeviceMemory& Borongui::FontLoaderVulkan::getFontDeviceMemory() const {
    return m_fontDeviceMemory;
}

const bool& Borongui::FontLoaderVulkan::CreateFontTexture() {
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

    if (!BGE_ASSERT_VKRESULT(vkCreateImage(BoronGui::getBackend()->getBoronGuiNeeds().device, &info, nullptr, &m_fontImage), "Failed to create fontImage")) {
        CreateError("vkCreateImage failed");
        return false;
    }

    VkMemoryRequirements memoryRequirements{};
    vkGetImageMemoryRequirements(BoronGui::getBackend()->getBoronGuiNeeds().device, m_fontImage, &memoryRequirements);

    VkMemoryAllocateInfo allocationInfo{};

    allocationInfo.allocationSize = memoryRequirements.size;
    allocationInfo.memoryTypeIndex = FindMemoryType(memoryRequirements.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, BoronGui::getBackend()->getBoronGuiNeeds().physicalDevice);
    allocationInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocationInfo.pNext = nullptr;

    if (!BGE_ASSERT_VKRESULT(vkAllocateMemory(BoronGui::getBackend()->getBoronGuiNeeds().device, &allocationInfo, nullptr, &m_fontDeviceMemory), "Failed to allocate memory for fontAtlasTexture")) {
        CreateError("vkAllocateMemory failed");
        return false;
    }
    
    if (!BGE_ASSERT_VKRESULT(vkBindImageMemory(BoronGui::getBackend()->getBoronGuiNeeds().device, m_fontImage, m_fontDeviceMemory, 0), "Failed to BindImageMemory")) {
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

    CreateBuffer(bufferSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, stagingBuffer, stagingBufferMemory, BoronGui::getBackend()->getBoronGuiNeeds().device, BoronGui::getBackend()->getBoronGuiNeeds().physicalDevice);

    void* data{};
    BGE_ASSERT_VKRESULT(vkMapMemory(BoronGui::getBackend()->getBoronGuiNeeds().device, stagingBufferMemory, 0, bufferSize, 0, &data), "Failed to map the staginBufferMemory");
    memcpy(data, m_fontLoadingStruct.font->getAtlasPixels().data(), static_cast<size_t>(bufferSize));
    vkUnmapMemory(BoronGui::getBackend()->getBoronGuiNeeds().device, stagingBufferMemory);
    
    VkCommandBuffer commandBuffer = BeginSingleTimeCommands(BoronGui::getBackend()->getBoronGuiNeeds().commandPool, BoronGui::getBackend()->getBoronGuiNeeds().device);
    
    vkCmdCopyBufferToImage(commandBuffer, stagingBuffer, m_fontImage, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &copyRegion);
    
    EndSingleTimeCommands(commandBuffer, BoronGui::getBackend()->getBoronGuiNeeds().graphicsQueue, BoronGui::getBackend()->getBoronGuiNeeds().device, BoronGui::getBackend()->getBoronGuiNeeds().commandPool);
    
    VkSamplerCreateInfo samplerInfo{};

    samplerInfo.minLod = 0;
    samplerInfo.maxLod = VK_LOD_CLAMP_NONE;
    samplerInfo.addressModeU = VK_SAMPLER_ADDRESS_MODE_REPEAT;
    samplerInfo.addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT;
    samplerInfo.addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT;
    samplerInfo.anisotropyEnable = false;
    samplerInfo.borderColor = VK_BORDER_COLOR_FLOAT_TRANSPARENT_BLACK;
    samplerInfo.compareEnable = false;
    samplerInfo.compareOp = VK_COMPARE_OP_NEVER;
    samplerInfo.flags = 0;
    samplerInfo.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
    samplerInfo.magFilter = VK_FILTER_LINEAR;
    samplerInfo.minFilter = VK_FILTER_LINEAR;
    samplerInfo.unnormalizedCoordinates = VK_FALSE;

    if (!BGE_ASSERT_VKRESULT(vkCreateSampler(BoronGui::getBackend()->getBoronGuiNeeds().device, &samplerInfo, nullptr, &m_sampler), "Failed to create sampler")) {
        return false;
    }

    vkDestroyBuffer(BoronGui::getBackend()->getBoronGuiNeeds().device, stagingBuffer, nullptr);
    vkFreeMemory(BoronGui::getBackend()->getBoronGuiNeeds().device, stagingBufferMemory, nullptr);

	return true;
}
#endif