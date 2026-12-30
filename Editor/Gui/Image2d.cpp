#include "Image2d.h"

#include "IRenderer.h"

#include "GraphicsAPI.h"

#ifdef BGE_WIN
#include <imgui_impl_dx11.h>
#endif

#ifdef BGE_VULKAN
#include <imgui_impl_vulkan.h>
#endif

void Image2d::Draw(ImVec2 size) {
    ImTextureID texture{};

#ifdef BGE_WIN 
    if (GraphicsAPI::getGraphicsAPIType() == GraphicsAPIType::DirectX11) {
        texture = (ImTextureID)m_graphicsTexture.shaderResourceView.Get();
    }
#endif
#ifdef BGE_VULKAN
    if (GraphicsAPI::getGraphicsAPIType() == GraphicsAPIType::Vulkan) {
        texture = (ImTextureID)m_graphicsTexture.descriptorSet;
    }
#endif

    ImGui::Image(texture, size);
}

bool Image2d::LoadImGuiImage(IRenderer* renderer, const fs::path& path) {
    if (m_loaded) {
        return true;
    }

    #ifdef BGE_VULKAN
        if (GraphicsAPI::getGraphicsAPIType() == GraphicsAPIType::Vulkan) {
            if (renderer == nullptr) {
                return false;
            }

            if (!m_texture.LoadVK(path, *renderer)) {
                return false;
            }

            m_graphicsTexture.descriptorSet = ImGui_ImplVulkan_AddTexture(
                m_texture.GetSampler(),
                m_texture.GetImageView(),
                VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL
            );

            if (m_graphicsTexture.descriptorSet == VK_NULL_HANDLE) {
                return false;
            }

            m_loaded = true;
            return true;
        }
    #endif

    #ifdef BGE_WIN
        if (GraphicsAPI::getGraphicsAPIType() == GraphicsAPIType::DirectX11) {
            if (renderer == nullptr) {
                return false;
            }

            if (!m_texture.Load(path, *renderer)) {
                return false;
            }

            m_graphicsTexture.shaderResourceView = m_texture.getSRV();

            if (m_graphicsTexture.shaderResourceView == nullptr) {
                return false;
            }

            m_loaded = true;
            return true;
        }
    #endif

    return false;
}

GraphicsTexture& Image2d::getGraphicsTexture() {
    return m_graphicsTexture;
}

const bool& Image2d::isLoaded() {
    return m_loaded;
}
