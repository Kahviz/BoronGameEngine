#include "RenderFactory.h"

#include "BoronPlatform.h"

#ifdef BGE_WIN
#include "Dx11/Dx11Renderer.h"
#endif

#ifdef BGE_VULKAN
#include "Vulkan/VulkanRender.h"
#endif

#include "GraphicsAPI.h"

std::unique_ptr<IRenderer> RenderFactory::Create() {
    switch (GraphicsAPI::getGraphicsAPIType()) {
    #ifdef BGE_WIN
        case GraphicsAPIType::DirectX11:
            return std::make_unique<Dx11Renderer>();
            break;
    #endif        
    #ifdef BGE_VULKAN
        case GraphicsAPIType::Vulkan:
            return std::make_unique<VulkanRender>();
            break;
    #endif
    default:
        return nullptr;
        break;
    }

    return nullptr;
}