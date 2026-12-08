#pragma once

#include "Font/IFontLoader.h"

namespace Borongui {
class FontLoaderDX11 : public Borongui::IFontLoader {
public:
	const bool& ILoad(Borongui::FontLoadingStruct& p_fontLoadingStruct) override;
};
};