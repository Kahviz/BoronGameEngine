#pragma once

#include "IFontLoader.h"
#include "Widgets/Text.h"

namespace Borongui {
    struct FontDrawingStruct {
        Borongui::IFontLoader* fontLoader{};
        const Text* text = nullptr;
    };
};