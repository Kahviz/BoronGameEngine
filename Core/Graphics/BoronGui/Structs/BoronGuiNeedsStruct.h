#pragma once

#include "GLOBALS.h"

#if DIRECTX11 == 1
#include <d3d11.h>
#include <wrl/client.h>
#endif

#if VULKAN == 1
#include "vulkan.h"
#endif

namespace Borongui {
#if DIRECTX11 == 1
    struct BoronGuiNeedsStruct {
        Microsoft::WRL::ComPtr<ID3D11Device> device = nullptr;
        Microsoft::WRL::ComPtr<ID3D11DeviceContext> deviceContext = nullptr;

        Microsoft::WRL::ComPtr<IDXGISwapChain> swapChain = nullptr;
    };
#endif

#if VULKAN == 1
    struct BoronGuiNeedsStruct {
        VkDevice device = VK_NULL_HANDLE;
        VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;

        VkRenderPass renderPass = VK_NULL_HANDLE;
        VkQueue graphicsQueue = VK_NULL_HANDLE;
        VkCommandPool commandPool = VK_NULL_HANDLE;
        VkCommandBuffer commandBuffer = VK_NULL_HANDLE;

        VkExtent2D swapchainExtent{};
    };
#endif
};