#pragma once

#include "BoronPlatform.h"

#ifdef BGE_WIN
#include <d3d11.h>
#include <wrl/client.h> 
#endif

#include <vulkan/vulkan.h>
struct GraphicsDevice {
    VkDevice vkDevice{};

#ifdef BGE_WIN
    Microsoft::WRL::ComPtr<ID3D11Device> dx11Device = nullptr;
#endif
};