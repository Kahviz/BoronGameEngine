#pragma once
#include <string>
#include <filesystem>
#include "GLOBALS.h"
#include <imgui.h>

#include "Logger/Logger.h"
#include "Releaser.h"
#include "Debugging/Functions/BGE_ASSERTS.h"

#if DIRECTX11 == 1
    #include <d3d11.h>
    #include <wrl/client.h>

    using Microsoft::WRL::ComPtr;
#endif

#include "Vulkan.h"

class IRenderer;

class Texture {
public:
    const int& getWidth() const;
    const int& getHeight() const;

    #if DIRECTX11 == 1
        Texture() : pTexture(nullptr) {}

        void SetSRV(ID3D11ShaderResourceView* srv);

        ID3D11ShaderResourceView* Load(fs::path path, IRenderer& renderer);

        ID3D11ShaderResourceView* GetSRV() const {
            return pTexture.Get();
        }

        ID3D11ShaderResourceView* const* GetAddressOf() const {
            return pTexture.GetAddressOf();
        }

        const ComPtr<ID3D11ShaderResourceView>& GetTextureComPtr() const {
            return pTexture;
        }

        ComPtr<ID3D11ShaderResourceView>& GetTextureComPtr() {
            return pTexture;
        }
    #endif

    #if VULKAN == 1
        VkImageView GetImageView() const { return m_imageView; }
        VkImageView& getImageView() { return m_imageView; }
        VkSampler GetSampler() const { return m_sampler; }
        VkSampler& getSampler() { return m_sampler; }
        VkImage& getImage() { return m_image; }
        const VkImage& getImage() const { return m_image; }

        bool LoadVK(const fs::path& path, IRenderer& renderer);
        void CreateImage(VkDevice p_device, VkPhysicalDevice p_physicalDevice, const uint32_t& p_width, const uint32_t& p_height, VkFormat p_format, VkImageTiling p_tiling, VkImageUsageFlags usage, VkMemoryPropertyFlags properties);
        void CopyBufferToImage(VkCommandBuffer p_commandBuffer, VkBuffer p_buffer, const uint32_t& p_width, const uint32_t& p_height);
        void Cleanup(VkDevice device);
        void CreateRenderTarget(VkDevice p_device, VkPhysicalDevice p_physicalDevice, const uint32_t& p_width, const uint32_t& p_height, VkRenderPass p_renderPass);
        void DestroyRenderTarget(VkDevice device);
        ImTextureID getImGuiTexture() const { return m_imGuiTexture; }
        VkFramebuffer getFramebuffer() const { return m_framebuffer; }
        VkFormat getFormat() const { return m_format; }
        VkDescriptorSet getDescriptorSet() const {
            if (this == nullptr) {
                return VK_NULL_HANDLE;
            }

            return m_descriptorSet;
        }
        void SetImGuiTexture(ImTextureID tex) { m_imGuiTexture = tex; }
    #endif

    const bool& IsLoaded() const {
        if (this == nullptr) {
            return false;
        }

        return m_loaded;
    }
private:
    bool m_loaded = false;
#if DIRECTX11 == 1
    ComPtr<ID3D11ShaderResourceView> pTexture;
#endif
#if VULKAN == 1
    VkImage m_image = VK_NULL_HANDLE;
    VkDeviceMemory m_imageMemory = VK_NULL_HANDLE;
    VkImageView m_imageView = VK_NULL_HANDLE;
    VkSampler m_sampler = VK_NULL_HANDLE;
    ImTextureID m_imGuiTexture = {};
    VkFramebuffer m_framebuffer = VK_NULL_HANDLE;
    VkRenderPass m_renderPass = VK_NULL_HANDLE;
    VkDescriptorSet m_descriptorSet = VK_NULL_HANDLE;
    VkFormat m_format = VK_FORMAT_R8G8B8A8_UNORM;
#endif
    int m_width = 0;
    int m_height = 0;
};