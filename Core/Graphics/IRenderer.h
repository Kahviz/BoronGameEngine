#pragma once

#include "GLOBALS.h"

#include "Camera/Camera.h"
#include <Window/Window.h>
#include "ECS.h"

#include "DX11.h"
#include "Vulkan.h"

class Texture;

class IRenderer
{
public:
    virtual ~IRenderer() = default;

    virtual bool Init(GLFWwindow* p_window) = 0;
    virtual void CleanUp() = 0;
    virtual void DrawFrame(float p_deltaTime, ECS& p_ecs) = 0;
    virtual void EndFrame() = 0;
    virtual void ClearBuffer(const float& p_red, const float& p_green, const float& p_blue) = 0;
    virtual Camera& getCamera() = 0;
    virtual void CreateSceneResources(int p_width, int p_height) = 0;
    virtual void ClearSceneBuffer(const float& p_red, const float& p_green, const float& p_blue) = 0;
    virtual Texture* getViewport() = 0;
    virtual void ReSizeWindow(int p_width, int p_height, Window* p_window) = 0;
    virtual void ReSizeViewport(int p_width, int p_height) = 0;

    virtual void setRenderTargetToScene() = 0;
    virtual void setRenderTargetToBackBuffer() = 0;

    #if DIRECTX11 == 1
        virtual ID3D11Device* getDevice() = 0;
        virtual ID3D11DeviceContext* getContext() = 0;
        virtual IDXGISwapChain* getSwapchain() = 0;
    #endif

    #if VULKAN == 1
        virtual VkCommandPool getCommandPool() = 0;
        virtual VkQueue getGraphicsQueue() = 0;
        virtual VkPhysicalDevice getPhysicalDevice() = 0;
        virtual VkExtent2D getSwapchainExtent() = 0;
        virtual VkDevice getDevice() = 0;
        virtual VkRenderPass getRenderPass() = 0;
        virtual VkPipeline getPipeline() = 0;
        virtual VkInstance& getInstance() = 0;

        virtual VkDescriptorPool& getImGuiPool() = 0;
        virtual VkDescriptorPool& getDescriptorPool() = 0;

        virtual std::vector<VkCommandBuffer> getCommandBuffers() = 0;
        virtual std::vector<VkImageView> getSwapChainImageViews() = 0;
        virtual uint32_t getGraphicsFamilyIndex() = 0;
        virtual VkCommandBuffer getCurrentFrameCommandBuffer() = 0;
        virtual void UpdateDescriptorSets(ECS& ecs) = 0;

        virtual void InitViewport() = 0;
    #endif
};
