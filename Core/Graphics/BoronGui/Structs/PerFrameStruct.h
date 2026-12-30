#pragma once

#include "BoronPlatform.h"

#ifdef BGE_WIN
#include <d3d11.h>
#endif

#ifdef BGE_VULKAN
#include <vulkan/vulkan.h>
#endif

namespace Borongui {
struct PerFrameStruct {
	#ifdef BGE_WIN
		ID3D11RenderTargetView* renderTargetView = nullptr;
	#endif

	#ifdef BGE_VULKAN
		VkCommandBuffer commandBuffer = VK_NULL_HANDLE;
	#endif
};
}