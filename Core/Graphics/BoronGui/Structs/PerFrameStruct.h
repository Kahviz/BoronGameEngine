#pragma once

#include "BoronPlatform.h"

#ifdef BGE_WIN
#include <d3d11.h>
#endif

#include <vulkan/vulkan.h>

namespace Borongui {
struct PerFrameStruct {
	#ifdef BGE_WIN
		ID3D11RenderTargetView* renderTargetView = nullptr;
	#endif

	VkCommandBuffer commandBuffer = VK_NULL_HANDLE;
};
}