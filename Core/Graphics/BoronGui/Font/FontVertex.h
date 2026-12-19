#pragma once

#include "BoronMathLibrary.h"
#include "GLOBALS.h"

#if VULKAN == 1
#include <array>
#include <vulkan/vulkan.h>
#endif

struct FontVertex {
	GPUVector4 color = { 0,0,0,1 };
	GPUVector2 position{};
	GPUVector2 guiPos{};
	GPUVector2 uv{};
	
	FontVertex() = default;

	FontVertex(const GPUVector2& p_position, const GPUVector2& p_uv)
		: position(p_position), uv(p_uv) {
	}

	FontVertex(const GPUVector4& p_color, const GPUVector2& p_position, const GPUVector2& p_uv)
		: color(p_color), position(p_position), uv(p_uv) {
	}

	FontVertex(const GPUVector4& p_color, const GPUVector2& p_position, const GPUVector2& p_guiPos, const GPUVector2& p_uv)
		: color(p_color), position(p_position), guiPos(p_guiPos), uv(p_uv) {
	}

	const float& getPositionX() const {
		return position.x;
	}

	const float& getPositionY() const {
		return position.y;
	}

	const float& getUVX() const {
		return uv.x;
	}

	const float& getUVY() const {
		return uv.y;
	}

#if VULKAN == 1
    static VkVertexInputBindingDescription getBindingDescription() {
        VkVertexInputBindingDescription bindingDescription{};

        bindingDescription.binding = 0;
        bindingDescription.stride = sizeof(FontVertex);
        bindingDescription.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;

        return bindingDescription;
    }

    static std::array<VkVertexInputAttributeDescription, 4> getAttributeDescriptions() {
        std::array<VkVertexInputAttributeDescription, 4> attributes{};

        //color
        attributes[0].binding = 0;
        attributes[0].location = 0;
        attributes[0].format = VK_FORMAT_R32G32B32A32_SFLOAT;
        attributes[0].offset = offsetof(FontVertex, color);

		//position
        attributes[1].binding = 0;
        attributes[1].location = 1;
        attributes[1].format = VK_FORMAT_R32G32_SFLOAT;
        attributes[1].offset = offsetof(FontVertex, position);

		//guiPos
		attributes[2].binding = 0;
		attributes[2].location = 2;
		attributes[2].format = VK_FORMAT_R32G32_SFLOAT;
		attributes[2].offset = offsetof(FontVertex, guiPos);

		//uv
		attributes[3].binding = 0;
		attributes[3].location = 3;
		attributes[3].format = VK_FORMAT_R32G32_SFLOAT;
		attributes[3].offset = offsetof(FontVertex, uv);

        return attributes;
    }
#endif
};