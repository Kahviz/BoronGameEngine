#include "FontRendererVulkan.h"

#if VULKAN == 1
bool Borongui::FontRendererVulkan::IInit() {
	return true;
}

bool Borongui::FontRendererVulkan::Destroy() {
	return true;
}

bool Borongui::FontRendererVulkan::DrawText(const Borongui::FontDrawingStruct& p_fontDrawingStruct) {
	return true;
}

bool Borongui::FontRendererVulkan::ReSize(const GPUVector2& p_newSize) {
	return true;
}
#endif