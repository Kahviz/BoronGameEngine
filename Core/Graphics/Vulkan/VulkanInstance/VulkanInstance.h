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
};
#endif