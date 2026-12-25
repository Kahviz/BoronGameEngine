#include "RenderFactory.h"

#include "GLOBALS.h"

#include "BoronPlatform.h"

#ifdef BGE_WIN
#include "Dx11/Dx11Renderer.h"
#endif

#include "Vulkan/VulkanRender.h"

#include "GraphicsAPI.h"

std::unique_ptr<IRenderer> RenderFactory::Create() {
    switch (GraphicsAPI::getGraphicsAPIType()) {
    #ifdef BGE_WIN
        case GraphicsAPIType::DirectX11:
            return std::make_unique<Dx11Renderer>();
            break;
    #endif        
    default:
        return std::make_unique<VulkanRender>();
        break;
    }

    return nullptr;
}