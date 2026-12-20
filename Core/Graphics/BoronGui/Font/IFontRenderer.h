#pragma once

#include "Font.h"

#include "Structs/FontDrawingStruct.h"

#ifdef DrawText //Some windows shii
#undef DrawText
#endif

#include "BoronMathLibrary.h"

namespace Borongui {
class IFontRenderer {
public:
	bool Init();
	virtual bool Destroy() = 0;

	virtual bool DrawText(const Borongui::FontDrawingStruct& p_fontDrawingStruct) = 0;
	virtual bool ReSize(const GPUVector2& p_newSize) = 0;

	virtual void UploadTextToBatch(const FontDrawingStruct& p_fontDrawingStruct) = 0;
	virtual void DrawBatch() = 0;

	bool isInited();
private:
	virtual bool IInit() = 0;

	bool m_inited = false;
};

namespace Creators {
	std::unique_ptr<IFontRenderer> CreateFontRenderer();
}
};