#include "FontRendererDX11.h"

#include "BoronGui.h"

#ifdef DrawText //Some windows shii
#undef DrawText
#endif

const bool& Borongui::FontRendrerDX11::IInit() {
	if (!CompileShaders()) {
		CreateError("Failed to compile dx11 text shaders");
		return false;
	}

	return true;
}

const bool& Borongui::FontRendrerDX11::Destroy() {
	return true;
}

const bool& Borongui::FontRendrerDX11::UploadText(const Borongui::TextLayout& p_textLayout) {
	return true;
}

const bool& Borongui::FontRendrerDX11::DrawText(const Borongui::Font& p_font) {
	return true;
}

const bool& Borongui::FontRendrerDX11::CompileShaders() {
	//BoronGui::getBackend()->getBoronGuiNeeds();

	return true;
}
