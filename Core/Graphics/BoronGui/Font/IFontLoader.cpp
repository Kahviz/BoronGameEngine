#include "IFontLoader.h"

#include "BoronPlatform.h"
#include "GraphicsAPI.h"
#include "Logger/Logger.h"

#ifdef BGE_WIN
#include "Backends/FontLoaderDX11.h"
#endif

#ifdef BGE_VULKAN
#include "Backends/FontLoaderVulkan.h"
#endif

bool Borongui::IFontLoader::load(Borongui::FontLoadingStruct& p_fontLoadingStruct) {
	if (isLoaded()) {
		CreateError("Already loaded");
		return false;
	}

	if (!p_fontLoadingStruct.font->isLoaded()) {
		CreateError("Font must be loaded before sending it to the gpu");
		return false;
	}

	const std::vector<unsigned char>& fontPixels = p_fontLoadingStruct.font->getAtlasPixels();
	const GPUVector2& fontSize = p_fontLoadingStruct.font->getAtlasSize();

	if (fontSize.x <= 0 || fontSize.y <= 0) {
		CreateError("Fontsize cannot be 0");
		return false;
	}

	if (fontPixels.empty()) {
		CreateError("Font pixel data is empty");
		return false;
	}

	if (!ILoad(p_fontLoadingStruct)) {
		CreateError("Failed to load the font with the backend");
		return false;
	}

	m_loaded = true;

	return true;
}

bool Borongui::IFontLoader::isLoaded() const {
	return m_loaded;
}

std::unique_ptr<Borongui::IFontLoader> Borongui::Creators::CreateFontLoader() {
	#ifdef BGE_WIN
		if (GraphicsAPI::getGraphicsAPIType() == GraphicsAPIType::DirectX11) {
			return std::make_unique<Borongui::FontLoaderDX11>();
		}
	#endif

	#ifdef BGE_VULKAN
		if (GraphicsAPI::getGraphicsAPIType() == GraphicsAPIType::Vulkan) {
			return std::make_unique<Borongui::FontLoaderVulkan>();
		}
	#endif
}
