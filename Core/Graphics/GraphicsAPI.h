#pragma once

#include "BoronPlatform.h"

enum class GraphicsAPIType {
    Vulkan,
    #ifdef BGE_WIN
        DirectX11
    #endif
};

class GraphicsAPI
{
public:
    static void setGraphicsAPIType(const GraphicsAPIType& p_graphicsAPI) {
        s_graphicsAPI = p_graphicsAPI;
    }

    static const GraphicsAPIType& getGraphicsAPIType() {
        return s_graphicsAPI;
    }
private:
    inline static GraphicsAPIType s_graphicsAPI = GraphicsAPIType::Vulkan;
};