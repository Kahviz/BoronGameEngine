#pragma once
#include "GLOBALS.h"
#include "Vulkan.h"

#if VULKAN == 1
#include "VulkanBuffer.h"
#include "IBackend.h"
#include "BoronMathLibrary.h"

namespace Borongui {
class BoronGui_implVulkan : public BoronGuiBackends::IBackend {
public:
    static void BeginFrame();
    static void SetupRenderState(VkCommandBuffer commandBuffer);
    static void EndFrame();
    static void resizeDescriptorPool(uint32_t p_newMaxTextures);
    static void destroyDescriptorPool();
    static void createDescriptorPool(uint32_t p_maxObjects);
    static void createTextureDescriptorSet();
    static void resizeTextureDescriptorSet();
    static void updateTextureDescriptors();
    static void allocateDescriptorSet();
    void Init() override;
    void Destroy() override;
    void ReSizeViewport(GPUVector2 p_newSize) override;
    void SetBoronGuiNeeds(Borongui::BoronGuiNeedsStruct& p_boronGuiNeeds) override;
    Borongui::BoronGuiNeedsStruct& getBoronGuiNeeds() override;
    void UpdatePerFrameOBJ(Borongui::PerFrameStruct& p_perFrameStuct) override;

    void UploadBatch(const std::vector<Vertex2d>& p_vertices, const std::vector<uint32_t>& p_indices) override;
    void DrawBatch() override;

    static bool InitPipeline();
private:
    struct GlobalPushConstant {
        GPUVector2 viewportSize{};
    };

    static GlobalPushConstant s_globalPushConstant;
    static VkShaderModule s_vertShaderModule;
    static VkShaderModule s_fragShaderModule;
    static Borongui::BoronGuiNeedsStruct s_boronGuiNeeds;
    static VkPipelineLayout s_pipelineLayout;
    static VkPipeline s_graphicsPipeline;
    static VulkanBuffer s_vkBuffer;
    static VulkanBuffer s_vkBufferIndex;

    static VkIndexType s_indexType;

    static VkCommandBuffer s_commandBuffer;

    static uint32_t s_indexCount;
    static uint32_t s_currentObjectCount;
    static VkDescriptorSet s_textureDescriptorSet;

    static VkDescriptorPool s_descriptorPool;

    static VkDescriptorSetLayout s_textureLayout;
};
};
#endif