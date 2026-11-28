#include "RenderFactory.h"

#include "GLOBALS.h"

#include "GraphicsBackends.h"

std::unique_ptr<IRenderer> RenderFactory::Create() {
    #if DIRECTX11 == 1
        //return std::make_unique<Dx11Renderer>();
    #elif VULKAN == 1
        //return std::make_unique<VulkanRenderer>();
    #else
    #error "No graphics backend selected"
    #endif

    return nullptr;
}