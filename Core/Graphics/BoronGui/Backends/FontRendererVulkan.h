#pragma once

#include "IFontRenderer.h"
#include "GLOBALS.h"

#if VULKAN == 1
#include "VulkanBuffer.h"

namespace Borongui {
class FontRendererVulkan : public Borongui::IFontRenderer {
public:
	bool IInit() override;
	bool Destroy() override;

	bool DrawText(const Borongui::FontDrawingStruct& p_fontDrawingStruct) override;
	bool ReSize(const GPUVector2& p_newSize) override;

	void UploadTextToBatch(const FontDrawingStruct& p_fontDrawingStruct) override;
	void DrawBatch() override;
private:
	bool createPipeline();
	bool createDescriptorPool();
	bool createDescriptorSetLayout();
	bool createBuffers(const Borongui::TextLayout& p_textLayout);
	bool createDescriptorSet(VkImageView p_fontImageView, VkSampler p_fontSampler);
	bool UploadText(const Borongui::TextLayout& p_textLayout);
	void Bind(VkCommandBuffer p_commandBuffer);
	void BindBuffers(VkCommandBuffer p_commandBuffer);
	void Draw(VkCommandBuffer p_commandBuffer);
	void UploadBatch();

	bool m_descriptorSetAllocated = false;

	uint32_t m_currentVertexCount = 0;
	uint32_t m_currentIndexCount = 0;

	uint32_t m_allocetedVertexCount = 120;
	uint32_t m_allocetedIndexCount = 144;

	GPUVector2 m_lastSize = { 0,0 };

	struct ViewportPushConstant {
		GPUVector2 viewportSize{};
	} m_viewportPushConstant;

	VkShaderModule m_vertShaderModule = VK_NULL_HANDLE;
	VkShaderModule m_fragShaderModule = VK_NULL_HANDLE;
	VkPipeline m_graphicsPipeline = VK_NULL_HANDLE;
	VkPipelineLayout m_pipelineLayout = VK_NULL_HANDLE;
	VkDescriptorPool m_descriptorPool = VK_NULL_HANDLE;
	VkDescriptorSet m_descriptorSet = VK_NULL_HANDLE;
	VkDescriptorSetLayout m_descriptorSetLayout = VK_NULL_HANDLE;

	VkImageView m_currentImageView = VK_NULL_HANDLE;
	VkSampler m_currentSampler = VK_NULL_HANDLE;

	VulkanBuffer m_vertexBuffer{};
	VulkanBuffer m_indexBuffer{};

	std::vector<FontVertex> m_batchVertices{};
	std::vector<uint32_t> m_batchIndices{};

	VkDeviceSize m_vertexCapacity = 0;
	VkDeviceSize m_indexCapacity = 0;
};
}
#endif