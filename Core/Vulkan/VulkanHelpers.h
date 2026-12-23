#pragma once

#include "GLOBALS.h"
#include "Vulkan.h"

#if VULKAN == 1
#include <filesystem>
#include <fstream>
#include <vector>
#include <string>
#include <stdexcept>

#include "BoronMathLibrary.h"
#include "Logger/Logger.h"

#include "BGE_ASSERTS.h"

struct UniformBufferObject {
    BML::Matrix4x4 model{};
    BML::Matrix4x4 view{};
    BML::Matrix4x4 proj{};
    GPUVector3 color{};
    float UsesTexture = 0.0f;
    BML::Matrix4x4 lightSpaceMatrix{};
};

inline std::vector<char> ReadFile(const std::string& filename) {
    std::ifstream file(filename, std::ios::ate | std::ios::binary);
    if (!file.is_open()) {
        CreateError("Failed to open file: " + filename);
    }

    size_t fileSize = (size_t)file.tellg();
    std::vector<char> buffer(fileSize);
    file.seekg(0);
    file.read(buffer.data(), fileSize);
    file.close();

    return buffer;
}

template<size_t N>
std::vector<char> ReadShader(const uint32_t(&shader)[N]) {
    const char* data = reinterpret_cast<const char*>(shader);

    return std::vector<char>(data, data + N * sizeof(uint32_t));
}

inline VkShaderModule CreateShaderModule(VkDevice device, const std::vector<char>& code) {
    VkShaderModuleCreateInfo createInfo{};
    createInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
    createInfo.codeSize = code.size();
    createInfo.pCode = reinterpret_cast<const uint32_t*>(code.data());

    VkShaderModule shaderModule = VK_NULL_HANDLE;
    BGE_ASSERT_VKRESULT(vkCreateShaderModule(device, &createInfo, nullptr, &shaderModule), "Failed to create shader module!");
    
    return shaderModule;
}

inline uint32_t FindMemoryType(uint32_t typeFilter, VkMemoryPropertyFlags properties, VkPhysicalDevice physicalDevice) {
    VkPhysicalDeviceMemoryProperties memProperties{};
    vkGetPhysicalDeviceMemoryProperties(physicalDevice, &memProperties);

    for (uint32_t i = 0; i < memProperties.memoryTypeCount; i++) {
        if ((typeFilter & (1 << i)) && (memProperties.memoryTypes[i].propertyFlags & properties) == properties) {
            return i;
        }
    }

    CreateError("Failed to find suitable memory type!");
}

inline VkFormat FindDepthFormat(VkPhysicalDevice physicalDevice) {
    std::vector<VkFormat> candidates = {
        VK_FORMAT_D32_SFLOAT,
        VK_FORMAT_D24_UNORM_S8_UINT,
        VK_FORMAT_D16_UNORM
    };

    for (VkFormat format : candidates) {
        VkFormatProperties props;
        vkGetPhysicalDeviceFormatProperties(physicalDevice, format, &props);

        if (props.optimalTilingFeatures & VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT) {
            return format;
        }
    }

    CreateError("Failed to find depth format!");

    return VK_FORMAT_UNDEFINED;
}
inline VkCommandBuffer BeginSingleTimeCommands(VkCommandPool commandPool,VkDevice device)
{
    VkCommandBufferAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    allocInfo.commandPool = commandPool;
    allocInfo.commandBufferCount = 1;

    VkCommandBuffer commandBuffer;
    vkAllocateCommandBuffers(device, &allocInfo, &commandBuffer);

    VkCommandBufferBeginInfo beginInfo{};
    beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;

    vkBeginCommandBuffer(commandBuffer, &beginInfo);
    return commandBuffer;
}

inline void EndSingleTimeCommands(VkCommandBuffer commandBuffer,VkQueue graphicsQueue, VkDevice device, VkCommandPool commandPool) {
    BGE_ASSERT_VKRESULT(vkEndCommandBuffer(commandBuffer), "Failed to end commandBuffer");

    VkSubmitInfo submitInfo{};
    submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submitInfo.commandBufferCount = 1;
    submitInfo.pCommandBuffers = &commandBuffer;

    vkQueueSubmit(graphicsQueue, 1, & submitInfo, VK_NULL_HANDLE);
    vkQueueWaitIdle(graphicsQueue);

    vkFreeCommandBuffers(device, commandPool, 1, &commandBuffer);
}

inline bool CreateBuffer(
    VkDeviceSize p_size,
    VkBufferUsageFlags p_usage,
    VkMemoryPropertyFlags p_properties,
    VkBuffer& p_buffer,
    VkDeviceMemory& p_bufferMemory,
    VkDevice p_device,
    VkPhysicalDevice p_physicalDevice
) {
    VkBufferCreateInfo bufferInfo{};
    bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    bufferInfo.size = p_size;
    bufferInfo.usage = p_usage;
    bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

    if (!BGE_ASSERT_VKRESULT(vkCreateBuffer(p_device, &bufferInfo, nullptr, &p_buffer), "Failed to create buffer!")) {
        return false;
    }

    VkMemoryRequirements memReq{};
    vkGetBufferMemoryRequirements(p_device, p_buffer, &memReq);

    VkMemoryAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocInfo.allocationSize = memReq.size;
    allocInfo.memoryTypeIndex = FindMemoryType(memReq.memoryTypeBits, p_properties, p_physicalDevice);

    if (!BGE_ASSERT_VKRESULT(vkAllocateMemory(p_device, &allocInfo, nullptr, &p_bufferMemory), "Failed to allocate buffer memory!")) {
        return false;
    }

    vkBindBufferMemory(p_device, p_buffer, p_bufferMemory, 0);

    return true;
}

inline VkPushConstantRange CreatePushConstantRange(VkShaderStageFlags p_stageFlags, uint32_t p_offset, uint32_t p_size) {
    VkPushConstantRange pushConstant{};
    pushConstant.stageFlags = p_stageFlags;
    pushConstant.offset = p_offset;
    pushConstant.size = p_size;

    return pushConstant;
}

inline void CopyBuffer(VkBuffer p_src, VkBuffer p_dst, VkDeviceSize p_size, VkCommandPool p_commandPool, VkDevice p_device, VkQueue p_graphicsQueue) {
    VkCommandBuffer commandPool = BeginSingleTimeCommands(p_commandPool, p_device);

    VkBufferCopy copy{};
    copy.size = p_size;

    vkCmdCopyBuffer(commandPool, p_src, p_dst, 1, &copy);

    EndSingleTimeCommands(commandPool, p_graphicsQueue, p_device, p_commandPool);
}

inline bool hasStencilComponent(VkFormat p_format) {
    return p_format == VK_FORMAT_D32_SFLOAT_S8_UINT ||
        p_format == VK_FORMAT_D24_UNORM_S8_UINT ||
        p_format == VK_FORMAT_D16_UNORM_S8_UINT;
}

inline bool isDepthFormat(VkFormat p_format) {
    return p_format == VK_FORMAT_D32_SFLOAT || p_format == VK_FORMAT_D16_UNORM || hasStencilComponent(p_format);
}

inline void TransitionImageLayout(
    VkCommandBuffer p_commandBuffer,
    VkFormat p_format,
    VkImageLayout p_oldLayout,
    VkImageLayout p_newLayout,
    VkImage p_image)
{
    VkImageMemoryBarrier barrier{};
    barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    barrier.oldLayout = p_oldLayout;
    barrier.newLayout = p_newLayout;
    barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.image = p_image;

    if (isDepthFormat(p_format)) {
        barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT;
        if (hasStencilComponent(p_format)) {
            barrier.subresourceRange.aspectMask |= VK_IMAGE_ASPECT_STENCIL_BIT;
        }
    }
    else {
        barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    }

    barrier.subresourceRange.baseMipLevel = 0;
    barrier.subresourceRange.levelCount = 1;
    barrier.subresourceRange.baseArrayLayer = 0;
    barrier.subresourceRange.layerCount = 1;

    VkPipelineStageFlags sourceStage{};
    VkPipelineStageFlags destinationStage{};

    if (p_oldLayout == VK_IMAGE_LAYOUT_UNDEFINED && p_newLayout == VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL) {
        barrier.srcAccessMask = 0;
        barrier.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        sourceStage = VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT;
        destinationStage = VK_PIPELINE_STAGE_TRANSFER_BIT;
    }
    else if (p_oldLayout == VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL && p_newLayout == VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL) {
        barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
        sourceStage = VK_PIPELINE_STAGE_TRANSFER_BIT;
        destinationStage = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
    }
    else if (p_oldLayout == VK_IMAGE_LAYOUT_UNDEFINED && p_newLayout == VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL) {
        if (!isDepthFormat(p_format)) {
            CreateError("Tried to transition a non-depth format to DEPTH_STENCIL_ATTACHMENT_OPTIMAL!");
            return;
        }

        barrier.srcAccessMask = 0;
        barrier.dstAccessMask = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
        sourceStage = VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT;
        destinationStage = VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
    }
    else {
        CreateError("Unsupported image layout transition!");
        return;
    }

    vkCmdPipelineBarrier(p_commandBuffer, sourceStage, destinationStage, 0, 0, nullptr, 0, nullptr, 1, &barrier);
}

#endif