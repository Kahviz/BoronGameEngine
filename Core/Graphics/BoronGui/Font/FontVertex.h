#pragma once

#include "BoronMathLibrary.h"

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
};