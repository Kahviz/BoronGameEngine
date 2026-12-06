#pragma once

#include "GLOBALS.h"

#include "IRenderer.h"

#if VULKAN == 1
#include "GraphicsSettings.h"

#include <vector>
#include <array>
#include <stdexcept>
#include <fstream>
#include <cstring>
#include <string>
#include "chrono"
#include "BoronMathLibrary.h"
#include "ScoreCounter.h"
#include <GLFW/glfw3.h>
#include "Vulkan/VulkanHelpers.h"
#include "Instances/Vertex.h"
#include <unordered_map>
#include "Mesh/Mesh.h"
#include "Mesh/Vulkan/MeshVulkan.h"
#include <Camera/Camera.h>

#include "ECS.h"
#include <memory>

//Imgui
#include "imgui.h"

//SubClasses
#include "VulkanDevice/VulkanDevice.h"
#include "VulkanInstance/VulkanInstance.h"
#include "VulkanSwapchain/VulkanSwapchain.h"
#include "VulkanCommandBuffer/VulkanCommandBuffer.h"
#include "VulkanPipeline/VulkanPipeline.h"

//VulkanBuffer
#include "VulkanBuffer.h"

class Texture;

class VulkanRender : public IRenderer {
public:
    VulkanRender();
    ~VulkanRender();

    bool Init(GLFWwindow* window) override;
    void CleanUp() override;
    void DrawFrame(float p_deltaTime, ECS& p_ecs) override;
    void EndFrame() override;
    void ClearBuffer(const float& p_red, const float& p_green, const float& p_blue) override;
    void ReSizeWindow(int p_width, int p_height, Window* p_window) override;

    Camera& getCamera() override;
    Texture* getViewport() override;

    void ReSizeViewport(int p_width, int p_height) override;

    void CreateSceneResources(int p_width, int p_height) override; //They are in different funcs
    void ClearSceneBuffer(const float& p_red, const float& p_green, const float& p_blue) override; //They are in different funcs

    void setRenderTargetToScene() override;
    void setRenderTargetToBackBuffer() override;

    //Vulkan Only overrides
    VkCommandPool getCommandPool() override;
    VkQueue getGraphicsQueue() override;
    VkPhysicalDevice getPhysicalDevice() override;
    VkExtent2D getSwapchainExtent() override;
    VkDevice getDevice() override;
    VkRenderPass getRenderPass() override;

    void CreateDepthResources(uint32_t width, uint32_t height);
    uint32_t GetImageIndex();
    void DrawMeshesForRecordCommandBuffer(VkCommandBuffer& cmd);
    void RecordCommandBuffer(const uint32_t& p_imageIndex, const bool& p_renderImGui, const bool& p_usesTexture);
    void CreateFramebuffers();
    void CreateImageViews();
    void CreateSwapchain(const int& p_width, const int& p_height);
    void createUniformBuffers();
    void ReallocateUniformBuffer(uint32_t newObjectCount, ECS* ecs = nullptr);
    void createDescriptorPool(uint32_t maxObjects);
    void UpdateDescriptorSets(ECS& ecs);
    void createDescriptorSets(ECS& ecs, uint32_t count);
    BML::Matrix4x4 CreateVulkanPerspective(float fovY, float aspect, float zNear, float zFar);
    BML::Matrix4x4 createModelMatrix(BML::Vector3 orientation, BML::Vector3 scale, BML::Vector3 pos);
    void updateUniformBuffer(ECS& ecs, EntityECS entity, uint32_t objectIndex, BML::Vector3 scale, BML::Vector3 Orientation, BML::Vector3 pos, BML::Int3 color);
    bool RenderAMesh(ECS& ecs, EntityECS entity);

    void RecordShadowCommandBuffer();

    VkCommandBuffer BeginSingleTimeCommands();

    void EndSingleTimeCommands(VkCommandBuffer commandBuffer);

    void createShadowResources();

    void createShadowRenderPass();

    void createShadowPipeline();
    void createViewportRenderPass();

    void CreateViewportDepthResources(uint32_t width, uint32_t height);

    void RecordViewportCommandBuffer();

    void InitViewport();

    //Getters
    VkPipeline GetPipeline() { return vkPipeline.GetGraphicsPipeline(); };
    VkInstance& GetInstance() { return vkInstance.GetInstance(); };

    VkDescriptorPool& GetImGuiPool() { return imguiPool; };
    VkDescriptorPool& getDescriptorPool() { return descriptorPool; };

    std::vector<VkCommandBuffer> GetCommandBuffers() { return vkCommandBuffer.GetCommandBuffers(); };
    uint32_t GetGraphicsFamilyIndex() { return vkDevice.GetFamilyIndex(); };
    std::vector<VkImageView> GetSwapChainImageViews() { return vkSwapchain.GetSwapchainImageViews(); };
    VkCommandBuffer GetCurrentFrameCommandBuffer() { return vkCommandBuffer.GetCommandBuffers()[currentFrame]; };
private:
    std::array<VkClearValue, 2> clearValues{};

    struct ShadowPushConstants {
        BML::Matrix4x4 lightSpaceMatrix;
        BML::Matrix4x4 model;
    };
    
    struct ShadowDrawCommand {
        const std::shared_ptr<Mesh>* mesh = nullptr;
        BML::Matrix4x4 modelMatrix{};
    };

    BML::Matrix4x4 lightSpaceMatrix;

    std::vector<ShadowDrawCommand> shadowDrawCommands;

    //SubClasses
    VulkanDevice vkDevice;
    VulkanInstance vkInstance;
    VulkanSwapchain vkSwapchain;
    VulkanCommandBuffer vkCommandBuffer;
    VulkanPipeline vkPipeline;
    Camera m_Camera;

    struct DrawCommand {
        const std::shared_ptr<Mesh>* mesh = nullptr;
        bool usesTexture = false;
        uint32_t objectIndex = 0;
        BML::Matrix4x4 modelMatrix = {};
    };

    uint32_t CurrentimageIndex = 0;
    bool framebufferResized = false;

    int currentFrame = 0;

    std::vector<UniformBufferObject> m_UniformBuffers;
    VulkanBuffer m_UniformBuffer{};

    uint32_t m_UniformBufferSize = 0;
    uint32_t m_CurrentObjectCount = 0;

    uint32_t imageIndex = 0;
    uint32_t dynamicAlignment = 0;

    VkViewport viewport{};
    VkRect2D scissor = {};

    std::unordered_map<const Mesh*, std::unique_ptr<MeshBackend>> meshCache = {};
    std::vector<DrawCommand> drawCommands = {};
    std::vector<uint32_t> drawObjectIndices = {};

    GLFWwindow* main_window = nullptr;

    VulkanBuffer uniformBuffer{};
    VkDescriptorPool descriptorPool = VK_NULL_HANDLE;
    VkDescriptorSet descriptorSet = VK_NULL_HANDLE;
    VkDescriptorPool imguiPool = VK_NULL_HANDLE;
    VkDeviceMemory indexBufferMemory = VK_NULL_HANDLE;
    VkSemaphore imageAvailableSemaphore = VK_NULL_HANDLE;
    VkSemaphore renderFinishedSemaphore = VK_NULL_HANDLE;
    VulkanBuffer indexBuffer{};
    VkFence inFlightFence = VK_NULL_HANDLE;
    VkRenderPass renderPass = VK_NULL_HANDLE;
    VulkanBuffer vertexBuffer{};

    //Depth
    VkImage depthImage = VK_NULL_HANDLE;
    VkDeviceMemory depthImageMemory = VK_NULL_HANDLE;
    VkImageView depthImageView = VK_NULL_HANDLE;
    VkFormat depthFormat = VK_FORMAT_D32_SFLOAT;


    // Shadow map
    VkCommandBuffer shadowCommandBuffer = VK_NULL_HANDLE;
    VkImage shadowImage = VK_NULL_HANDLE;
    VkImageView shadowImageView = VK_NULL_HANDLE;
    VkDeviceMemory shadowImageMemory = VK_NULL_HANDLE;
    VkSampler shadowSampler = VK_NULL_HANDLE;
    VkRenderPass shadowRenderPass = VK_NULL_HANDLE;
    VkPipeline shadowPipeline = VK_NULL_HANDLE;
    VkPipelineLayout shadowPipelineLayout = VK_NULL_HANDLE;
    VkFramebuffer shadowFramebuffer = VK_NULL_HANDLE;

    std::unique_ptr<Texture> viewportTexture;

    VkFramebuffer viewportFramebuffer = VK_NULL_HANDLE;
    ImTextureID viewportDescriptor = {};
    VkRenderPass viewportRenderPass = VK_NULL_HANDLE;

    VkImage viewportDepthImage = VK_NULL_HANDLE;
    VkDeviceMemory viewportDepthMemory = VK_NULL_HANDLE;
    VkImageView viewportDepthView = VK_NULL_HANDLE;
    VkCommandBuffer viewportCommandBuffer = VK_NULL_HANDLE;

    bool descriptorsDirty = true;

    //Multi Desc
    std::vector<VkDescriptorSet> descriptorSets;
};
#endif