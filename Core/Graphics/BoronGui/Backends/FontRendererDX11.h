#pragma once

#include "Font/IFontRenderer.h"

namespace Borongui {
class FontRendrerDX11 : public Borongui::IFontRenderer {
public:
	const bool& IInit() override;
	const bool& Destroy() override;

	const bool& UploadText(const Borongui::TextLayout& p_textLayout) override;
	const bool& DrawText(const Borongui::Font& p_font) override;
private:
	const bool& CompileShaders();
};
};