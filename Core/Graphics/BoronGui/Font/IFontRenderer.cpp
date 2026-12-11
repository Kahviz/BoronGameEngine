#include "IFontRenderer.h"

#include <memory>

#include "GLOBALS.h"

#if DIRECTX11 == 1
#include "Backends/FontRendererDX11.h"
#endif

#if VULKAN == 1
//#error "implement"
#endif

#include "Logger/Logger.h"

const bool& Borongui::IFontRenderer::Init() {
	if (m_inited) {
		CreateError("Already inited");
		return false;
	}

	m_inited = true;

	return IInit();
}

const bool& Borongui::IFontRenderer::isInited() {
	return m_inited;
}

std::unique_ptr<Borongui::IFontRenderer> Borongui::Creators::CreateFontRenderer() {
#if DIRECTX11 == 1
	return std::make_unique<Borongui::FontRendrerDX11>();
#else
#error "Not implemented yet the text"
	return nullptr;
#endif
}
