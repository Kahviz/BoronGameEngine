#pragma once

#include "IFontRenderer.h"
#include "GLOBALS.h"

#if VULKAN == 1
namespace Borongui {
class FontRendererVulkan : public IFontRenderer {
public:
	bool IInit() override;
	bool Destroy() override;

	bool DrawText(const Borongui::FontDrawingStruct& p_fontDrawingStruct) override;
	bool ReSize(const GPUVector2& p_newSize) override;
private:
	bool createPipeline();
	bool createDescriptorPool();
	bool createDescriptorSetLayout();
	bool createDescriptorSet(VkImageView p_fontImageView, VkSampler p_fontSampler);
	bool UploadText(const Borongui::TextLayout& p_textLayout);

	bool m_descriptorSetAllocated = false;

	struct ViewportPushConstant {
		GPUVector2 viewportSize{};
	};

	VkShaderModule m_vertShaderModule = VK_NULL_HANDLE;
	VkShaderModule m_fragShaderModule = VK_NULL_HANDLE;
	VkPipeline m_graphicsPipeline = VK_NULL_HANDLE;
	VkPipelineLayout m_pipelineLayout = VK_NULL_HANDLE;
	VkDescriptorPool m_descriptorPool = VK_NULL_HANDLE;
	VkDescriptorSet m_descriptorSet = VK_NULL_HANDLE;
	VkDescriptorSetLayout m_descriptorSetLayout = VK_NULL_HANDLE;

	VkImageView m_currentImageView = VK_NULL_HANDLE;
	VkSampler m_currentSampler = VK_NULL_HANDLE;
};
}
#endif