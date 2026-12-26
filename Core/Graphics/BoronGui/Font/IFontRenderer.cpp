#include "IFontRenderer.h"

#include <memory>

#include "BoronPlatform.h"
#include "GraphicsAPI.h"

#ifdef BGE_WIN
#include "Backends/FontRendererDX11.h"
#endif

#include "Backends/FontRendererVulkan.h"

#include "Logger/Logger.h"

bool Borongui::IFontRenderer::Init() {
	if (m_inited) {
		CreateError("Already inited");
		return false;
	}

	m_inited = true;

	return IInit();
}

bool Borongui::IFontRenderer::isInited() {
	return m_inited;
}

std::unique_ptr<Borongui::IFontRenderer> Borongui::Creators::CreateFontRenderer() {
	#ifdef BGE_WIN
		if (GraphicsAPI::getGraphicsAPIType() == GraphicsAPIType::DirectX11) {
			CreateInfo("Using Dx11 in IFontRenderer");
			return std::make_unique<Borongui::FontRendererDX11>();
		}
	#endif

	if (GraphicsAPI::getGraphicsAPIType() == GraphicsAPIType::Vulkan) {
		CreateInfo("Using Vulkan in IFontRenderer");
		return std::make_unique<Borongui::FontRendererVulkan>();
	}
}
