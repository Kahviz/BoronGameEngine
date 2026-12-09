#pragma once
#include "Font.h"
#include "TextLayout/TextLayout.h"

namespace Borongui {
class IFontRenderer {
public:
	const bool& Init();
	virtual const bool& Destroy() = 0;

	virtual const bool& UploadText(const Borongui::TextLayout& p_textLayout) = 0;
	virtual const bool& DrawText(const Borongui::Font& p_font) = 0;

	const bool& isInited();
private:
	virtual const bool& IInit() = 0;

	bool m_inited = false;
};

namespace Creators {
	std::unique_ptr<IFontRenderer> CreateFontRenderer();
}
};