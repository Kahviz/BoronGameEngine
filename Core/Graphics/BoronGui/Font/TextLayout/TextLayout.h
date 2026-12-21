#pragma once

#include <vector>
#include <stdint.h>

#include "BoronMathLibrary.h"
#include "Font/Font.h"

#include "FontVertex.h"

namespace Borongui {
	class TextLayout {
	public:
        bool Build(const GPUVector2& p_guiPos, const GPUVector4& p_color, const std::string& p_text, const Borongui::Font& p_font, const int& p_lineHeight);

        const std::vector<FontVertex>& getVertices() const;
        const std::vector<uint32_t>& getIndices() const;

        std::vector<FontVertex>& getVertices();
        std::vector<uint32_t>& getIndices();

        const BML::Vec2& getSize() const;
        const BML::Vec2& getBoundsCenter() const;
	private:
        std::vector<FontVertex> m_vertices{};
        std::vector<uint32_t> m_indices{};

        char m_previousCharacter = '\0';

        BML::Vec2 m_size{ 0.0f, 0.0f };
        BML::Vec2 m_boundsCenter{ 0.0f, 0.0f };
    };
};