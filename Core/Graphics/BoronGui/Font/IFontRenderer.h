#pragma once

#include "Font.h"

#include "TextLayout/TextLayout.h"
#include "Widgets/Text.h"

#ifdef DrawText //Some windows shii
#undef DrawText
#endif

namespace Borongui {
class IFontRenderer {
public:
	const bool& Init();
	virtual const bool& Destroy() = 0;

	virtual const bool& DrawText(const Borongui::Text& p_text) = 0;

	const bool& isInited();
private:
	virtual const bool& IInit() = 0;

	bool m_inited = false;
};

namespace Creators {
	std::unique_ptr<IFontRenderer> CreateFontRenderer();
}
};