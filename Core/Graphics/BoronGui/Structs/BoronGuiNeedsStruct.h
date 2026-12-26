#pragma once

#include "BoronPlatform.h"

#ifdef BGE_WIN
#include <d3d11.h>
#endif

#include <vulkan/vulkan.h>
#include "GraphicsDevice.h"

namespace Borongui {
    struct BoronGuiNeedsStruct {
        GraphicsDevice device{};

        union {
            struct {
                VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;
                VkRenderPass renderPass = VK_NULL_HANDLE;
                VkQueue graphicsQueue = VK_NULL_HANDLE;
                VkCommandPool commandPool = VK_NULL_HANDLE;
                VkCommandBuffer commandBuffer = VK_NULL_HANDLE;
                VkExtent2D swapchainExtent{};
            } vulkan;

        #ifdef BGE_WIN
            struct {
                ID3D11DeviceContext* deviceContext = nullptr;
                IDXGISwapChain* swapChain = nullptr;
            } dx11;
        #endif
        };
    };
}
