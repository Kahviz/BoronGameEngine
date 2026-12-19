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
	VkPipeline m_pipeline = VK_NULL_HANDLE;
};
}
#endif