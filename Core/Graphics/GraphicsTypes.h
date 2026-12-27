#pragma once

#include "BoronPlatform.h"
#include <vulkan/vulkan.h>

#ifdef BGE_WIN
#include <d3d11.h>
#include <wrl/client.h>
#endif

#include "GraphicsAPI.h"

struct GraphicsDevice {
    VkDevice vkDevice = VK_NULL_HANDLE;

    #ifdef BGE_WIN
        Microsoft::WRL::ComPtr<ID3D11Device> dx11Device;
    #endif
};

struct GraphicsTexture {
    VkDescriptorSet descriptorSet = VK_NULL_HANDLE;

    #ifdef BGE_WIN
        Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> shaderResourceView;
    #endif

    void* getTexture() const {
        #ifdef BGE_WIN
            if (shaderResourceView) {
                return static_cast<void*>(shaderResourceView.Get());
            }
        #endif

        return reinterpret_cast<void*>(descriptorSet);
    }
};