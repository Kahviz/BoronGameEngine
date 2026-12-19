#pragma once

#include "IFontLoader.h"
#include "GLOBALS.h"

#if VULKAN == 1
namespace Borongui {
class FontLoaderVulkan : public Borongui::IFontLoader {
public:
	FontLoaderVulkan();
	~FontLoaderVulkan();

	bool ILoad(Borongui::FontLoadingStruct& p_fontLoadingStruct) override;

	const VkImage& getFontImage() const;
	const VkSampler& getSampler() const;
	const VkImageView& getImageView() const;
	const VkDeviceMemory& getFontDeviceMemory() const;
private:
	const bool& CreateFontTexture();

	Borongui::FontLoadingStruct m_fontLoadingStruct{};

	VkImage m_fontImage = VK_NULL_HANDLE;
	VkDeviceMemory m_fontDeviceMemory = VK_NULL_HANDLE;
	VkSampler m_sampler = VK_NULL_HANDLE;
	VkImageView m_fontImageView = VK_NULL_HANDLE;
};
}
#endif