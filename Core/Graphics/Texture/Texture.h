#pragma once
#include <string>
#include <filesystem>
#include "GLOBALS.h"
#include <imgui.h>

#include "Logger/Logger.h"
#include "Releaser.h"
#include "Debugging/Functions/BGE_ASSERTS.h"

#include "BoronPlatform.h"

#ifdef BGE_WIN
#include <d3d11.h>
#include <wrl/client.h>
#endif

#ifdef BGE_VULKAN
#include "vulkan/vulkan.h"
#endif

class IRenderer;

class Texture {
public:
    const int& getWidth() const;
    const int& getHeight() const;

#ifdef BGE_WIN
    void SetSRV(ID3D11ShaderResourceView* srv);

    ID3D11ShaderResourceView* Load(fs::path path, IRenderer& renderer);

    ID3D11ShaderResourceView* getSRV() const {
        return pTexture.Get();
    }

    ID3D11ShaderResourceView* const* GetAddressOf() const {
        return pTexture.GetAddressOf();
    }

    const Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>& getTextureComPtr() const;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>& getTextureComPtr();
#endif

#ifdef BGE_VULKAN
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
#endif
    void SetImGuiTexture(ImTextureID tex) { m_imGuiTexture = tex; }

    const bool& IsLoaded() const {
        if (this == nullptr) {
            return false;
        }

        return m_loaded;
    }

    void setLoaded(const bool& p_loaded);
private:
    bool m_loaded = false;
#ifdef BGE_WIN
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> pTexture = nullptr;
#endif
    ImTextureID m_imGuiTexture = {};

#ifdef BGE_VULKAN
    VkImage m_image = VK_NULL_HANDLE;
    VkDeviceMemory m_imageMemory = VK_NULL_HANDLE;
    VkImageView m_imageView = VK_NULL_HANDLE;
    VkSampler m_sampler = VK_NULL_HANDLE;
    VkFramebuffer m_framebuffer = VK_NULL_HANDLE;
    VkRenderPass m_renderPass = VK_NULL_HANDLE;
    VkDescriptorSet m_descriptorSet = VK_NULL_HANDLE;
    VkFormat m_format = VK_FORMAT_R8G8B8A8_UNORM;
#endif

    int m_width = 0;
    int m_height = 0;
};