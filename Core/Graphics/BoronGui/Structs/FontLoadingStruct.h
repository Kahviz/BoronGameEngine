#pragma once

#include "GLOBALS.h"

#if DIRECTX11 == 1
#include <d3d11.h>
#endif

#include "Font.h"

namespace Borongui {
#if DIRECTX11 == 1
struct FontLoadingStruct {
    ID3D11Device* device = nullptr;

    Borongui::Font font{};
};
#endif
#if VULKAN == 1
struct FontLoadingStruct {
    VkDevice device = VK_NULL_HANDLE;

    Borongui::Font font{};
};
#endif
};