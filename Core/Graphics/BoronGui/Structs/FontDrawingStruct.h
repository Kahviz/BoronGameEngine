#pragma once

#include "IFontLoader.h"
#include "Widgets/Text.h"

namespace Borongui {
    struct FontDrawingStruct {
        Borongui::IFontLoader* fontLoader{};
        Borongui::Text text;
    };
};