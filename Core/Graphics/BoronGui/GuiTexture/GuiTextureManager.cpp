#include "GuiTextureManager.h"
#include "Logger/Logger.h"

BGUIID GuiTextureManager::s_currentTextureID = 1;
std::vector<Texture> GuiTextureManager::s_textures{};

[[nodiscard]]
const BGUIID& GuiTextureManager::getCurrentTextureID() {
    return s_currentTextureID;
}

std::vector<Texture>& GuiTextureManager::getTextures() {
    return s_textures;
}

[[nodiscard]]
BU32 GuiTextureManager::genNewTextureID() {
    if (s_currentTextureID == BU32_MAX) [[unlikely]] {
        CreateError("textureID is too big! ( 4,294,967,294 ), how did we get here.");
        return BU32_MAX;
    }

    return s_currentTextureID++;
}

[[nodiscard]]
const BUSize& GuiTextureManager::getTextureCount() {
    return s_textures.size();
}