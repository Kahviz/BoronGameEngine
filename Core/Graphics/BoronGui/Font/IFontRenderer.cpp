#include "IFontRenderer.h"

#include <memory>

#include "GLOBALS.h"

#if VULKAN == 1
#include <Backends/FontRendererVulkan.h>
#endif

#if DIRECTX11 == 1
#include "Backends/FontRendererDX11.h"
#endif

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
	#if DIRECTX11 == 1
		return std::make_unique<Borongui::FontRendererDX11>();
	#else
		return std::make_unique<Borongui::FontRendererVulkan>();
	#endif
}
