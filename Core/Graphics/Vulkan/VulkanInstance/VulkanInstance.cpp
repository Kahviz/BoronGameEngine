#include "VulkanInstance.h"
#include <iostream>

#include "Vulkan.h"
#include "BGE_ASSERTS.h"

#if VULKAN == 1
bool VulkanInstance::Init() {
    uint32_t extCount = 0;
    const char** extensions = glfwGetRequiredInstanceExtensions(&extCount);

    VkApplicationInfo appInfo{};
    appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    appInfo.pApplicationName = "BoronGameEngine";
    appInfo.applicationVersion = VK_MAKE_VERSION(1, 0, 0);
    appInfo.engineVersion = VK_MAKE_VERSION(1, 0, 0);

    uint32_t apiVersion = VK_API_VERSION_1_0;

    if (vkEnumerateInstanceVersion(&apiVersion) != VK_SUCCESS) {
        apiVersion = VK_API_VERSION_1_0;
    }

    appInfo.apiVersion = apiVersion;

    VkInstanceCreateInfo instInfo{};

    instInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    instInfo.pApplicationInfo = &appInfo;
    instInfo.enabledExtensionCount = extCount;
    instInfo.ppEnabledExtensionNames = extensions;

    #if VALIDATIONLAYERS == 1
        instInfo.enabledLayerCount = static_cast<uint32_t>(m_validationLayers.size());

        instInfo.ppEnabledLayerNames = m_validationLayers.data();
    #else
        deviceCreateInfo.enabledLayerCount = 0;
        deviceCreateInfo.ppEnabledLayerNames = nullptr;
    #endif

    BGE_ASSERT_VKRESULT(vkCreateInstance(&instInfo, nullptr, &m_instance), "Vulkan instance creation failed!");

    CreateInfo("Vulkan instance created");

    return true;
}

VkInstance& VulkanInstance::getInstance() {
    return m_instance;
}

const VkInstance& VulkanInstance::getInstance() const {
    return m_instance;
}
#endif