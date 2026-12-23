#pragma once
#include "GLOBALS.h"

#if VULKAN == 1
#include <GLFW/glfw3.h>
#include <vulkan/vulkan.h>
#include "Logger/Logger.h"

class VulkanInstance {
public:
	bool Init();

	VkInstance& getInstance();
	const VkInstance& getInstance() const;
private:
	VkInstance m_instance = VK_NULL_HANDLE;

	std::vector<const char*> m_validationLayers = { "VK_LAYER_KHRONOS_validation" };
	std::vector<const char*> m_extensions = { VK_KHR_SWAPCHAIN_EXTENSION_NAME };
};
#endif