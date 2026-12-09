#pragma once

#include <vector>
#include <stdint.h>

#include "BoronMathLibrary.h"
#include "Font/Font.h"

#include "FontVertex.h"

namespace Borongui {
	class TextLayout {
	public:
        const bool& Build(const std::string& p_text, const Borongui::Font& p_font, const int& p_lineHeight);
	private:
        std::vector<FontVertex> m_mesh{};
        std::vector<uint32_t> m_indices{};

        char m_previousCharacter = '\0';
    };
};