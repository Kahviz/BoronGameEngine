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
    vkEndCommandBuffer(commandBuffer);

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
#endif