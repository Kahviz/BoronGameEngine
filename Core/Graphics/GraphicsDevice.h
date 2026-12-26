#pragma once

#include "BoronPlatform.h"
#include <vulkan/vulkan.h>

#ifdef BGE_WIN
#include <d3d11.h>
#include <wrl/client.h>
#endif

struct GraphicsDevice {
    VkDevice vkDevice = VK_NULL_HANDLE;

    #ifdef BGE_WIN
        Microsoft::WRL::ComPtr<ID3D11Device> dx11Device;
    #endif
};
