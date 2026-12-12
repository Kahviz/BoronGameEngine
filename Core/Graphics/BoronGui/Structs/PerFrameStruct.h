#pragma once

#include "GLOBALS.h"

#if DIRECTX11 == 1
#include <d3d11.h>
#endif

#if VULKAN == 1
#include <vulkan.h>
#endif

namespace Borongui {
struct PerFrameStruct {
	#if DIRECTX11 == 1
		ID3D11RenderTargetView* renderTargetView = nullptr;
	#endif

	#if VULKAN == 1 
		VkCommandBuffer commandBuffer = VK_NULL_HANDLE;
	#endif
};
}