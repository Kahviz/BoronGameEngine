#pragma once

#include <vector>
#include <stdint.h>

#include "BoronMathLibrary.h"
#include "Font/Font.h"

#include "FontVertex.h"

namespace Borongui {
	class TextLayout {
	public:
        bool Build(const GPUVector4& p_color, const std::string& p_text, const Borongui::Font& p_font, const int& p_lineHeight);
        const std::vector<FontVertex>& getVertices() const;
        const std::vector<uint32_t>& getIndices() const;
	private:
        std::vector<FontVertex> m_vertices{};
        std::vector<uint32_t> m_indices{};

        char m_previousCharacter = '\0';
    };
};