#pragma once

#include "IFontLoader.h"

namespace Borongui {
class FontLoaderVulkan : public Borongui::IFontLoader {
public:
	bool ILoad(Borongui::FontLoadingStruct& p_fontLoadingStruct) override;
private:

};
}