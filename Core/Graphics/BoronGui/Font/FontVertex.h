#pragma once

#include "BoronMathLibrary.h"

struct FontVertex {
	GPUVector2 position{};
	GPUVector2 uv{};

	FontVertex() = default;

	FontVertex(GPUVector2 p_position, GPUVector2 p_uv)
		: position(p_position), uv(p_uv) {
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