#pragma once

#include "GLOBALS.h"

namespace Borongui {
#if VULKAN == 1
#include "vulkan/vulkan.h"
struct TextureLoadingStruct {
	VkSampler sampler{};
	VkImageView imageView{};
	VkImageLayout layout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
};
#endif
}