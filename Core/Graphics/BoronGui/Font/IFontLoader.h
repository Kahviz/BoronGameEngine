#pragma once

#include "FontLoadingStruct.h"

namespace Borongui {
class IFontLoader {
public:
	bool load(Borongui::FontLoadingStruct& p_fontLoadingStruct);
	bool isLoaded() const;
private:
	virtual bool ILoad(Borongui::FontLoadingStruct& p_fontLoadingStruct) = 0;

	bool m_loaded = false;
};

namespace Creators {
	std::unique_ptr<IFontLoader> CreateFontLoader();
}
};