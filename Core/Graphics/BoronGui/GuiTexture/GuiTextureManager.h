#pragma once

#include <stdint.h>
#include <vector>

#include "BoronGuiTypes.h"
#include "BoronTypes.h"

#include "Texture.h"

class GuiTextureManager {
public:
	virtual ~GuiTextureManager() = default;

	static const BGUIID& getCurrentTextureID();
	static std::vector<Texture>& getTextures();
	static BU32 genNewTextureID();
	static const BUSize& getTextureCount();
private:
	static BGUIID s_currentTextureID;
	static std::vector<Texture> s_textures;
};