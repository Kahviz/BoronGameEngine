#pragma once

#include "Font.h"

#include "BoronGuiTypes.h"

#ifdef DrawText //Some windows shii
#undef DrawText
#endif

namespace Borongui {
class IFontRenderer {
public:
	bool Init();
	virtual bool Destroy() = 0;

	virtual bool DrawText(const FontDrawingStruct& p_fontDrawingStruct) = 0;

	bool isInited();
private:
	virtual bool IInit() = 0;

	bool m_inited = false;
};

namespace Creators {
	std::unique_ptr<IFontRenderer> CreateFontRenderer();
}
};