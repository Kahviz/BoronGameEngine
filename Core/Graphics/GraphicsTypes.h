#pragma once

#include "BoronPlatform.h"

#ifdef BGE_VULKAN
#include <vulkan/vulkan.h>
#endif

#ifdef BGE_WIN
#include <d3d11.h>
#include <wrl/client.h>
#endif

#include "GraphicsAPI.h"

struct GraphicsDevice {
    #ifdef BGE_VULKAN
        VkDevice vkDevice = VK_NULL_HANDLE;
    #endif

    #ifdef BGE_WIN
        Microsoft::WRL::ComPtr<ID3D11Device> dx11Device;
    #endif
};

struct GraphicsTexture {
    #ifdef BGE_VULKAN
        VkDescriptorSet descriptorSet = VK_NULL_HANDLE;
    #endif

    #ifdef BGE_WIN
        Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> shaderResourceView;
    #endif

    void* getTexture() const {
        #ifdef BGE_WIN
            if (shaderResourceView) {
                return static_cast<void*>(shaderResourceView.Get());
            }
        #endif

        #ifdef BGE_VULKAN
            return reinterpret_cast<void*>(descriptorSet);
        #endif
    }
};