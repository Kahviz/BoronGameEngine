#pragma once

#include "BoronGuiTypes.h"

namespace Borongui {
class IFontLoader {
public:
	const bool& load(Borongui::FontLoadingStruct& p_fontLoadingStruct);
	const bool& isLoaded() const;
private:
	virtual const bool& ILoad(Borongui::FontLoadingStruct& p_fontLoadingStruct) = 0;

	bool m_loaded = false;
};

namespace Creators {
	std::unique_ptr<IFontLoader> CreateFontLoader();
}
};