#pragma once

#include <string>

#include <imgui.h>

#include "BoronPlatform.h"
#include "GLOBALS.h"
#include "Texture.h"

#include "GraphicsTypes.h"

class IRenderer;
class Image2d {
public:
	void Draw(ImVec2 size);
	bool LoadImGuiImage(IRenderer* renderer, const fs::path& path);

	GraphicsTexture& getGraphicsTexture();

	const bool& isLoaded();
private:
	Texture m_texture;

	GraphicsTexture m_graphicsTexture{};

	bool m_loaded = false;
};