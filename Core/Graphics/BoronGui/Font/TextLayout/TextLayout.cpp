#include "TextLayout.h"

#include "Logger/Logger.h"
#include "Formats/UTF-8.h"

bool Borongui::TextLayout::Build(const GPUVector2& p_guiPos, const GPUVector4& p_color, const std::string& p_text, const Borongui::Font& p_font, const int& p_lineHeight) {
    m_vertices.clear();
    m_indices.clear();

	if (!p_font.isLoaded()) {
		CreateError("Font has to be loadded before building text");
        return false;
	}

	if (p_text.empty()) {
		return true;
	}

	float cursorX = 0.0f;
	float cursorY = 0.0f;

    std::vector<uint32_t> characters = UTF8::DecodeUTF8(p_text);

    int ascent = 0;
    int descent = 0;
    int lineGap = 0;

    stbtt_GetFontVMetrics(&p_font.getFontInfo(), &ascent, &descent, &lineGap);

    float baseline = ascent * p_font.getScale();

    for (uint32_t character : characters) {
        if (character == '\n') {
            cursorX = 0.0f;
            cursorY += p_lineHeight;
            m_previousCharacter = '\0';
            continue;
        }

        const Glyph& glyph = p_font.getGlyph(character);

        if (m_previousCharacter != '\0') {
            cursorX += p_font.getKerning(m_previousCharacter, character) * p_font.getScale();
        }

        if (character != ' ') {
            float x0 = cursorX + glyph.offset.x();
            float x1 = x0 + glyph.size.x();

            float y0 = cursorY - baseline - glyph.offset.y();
            float y1 = y0 - glyph.size.y();

            uint32_t startIndex = static_cast<uint32_t>(m_vertices.size());

            m_vertices.emplace_back(p_color, GPUVector2(x0, y0), p_guiPos, GPUVector2(glyph.uv1.x(), glyph.uv1.y()));
            m_vertices.emplace_back(p_color, GPUVector2(x1, y0), p_guiPos, GPUVector2(glyph.uv2.x(), glyph.uv1.y()));
            m_vertices.emplace_back(p_color, GPUVector2(x1, y1), p_guiPos, GPUVector2(glyph.uv2.x(), glyph.uv2.y()));
            m_vertices.emplace_back(p_color, GPUVector2(x0, y1), p_guiPos, GPUVector2(glyph.uv1.x(), glyph.uv2.y()));

            m_indices.push_back(startIndex + 0);
            m_indices.push_back(startIndex + 1);
            m_indices.push_back(startIndex + 2);

            m_indices.push_back(startIndex + 2);
            m_indices.push_back(startIndex + 3);
            m_indices.push_back(startIndex + 0);
        }

        cursorX += glyph.advanceWidth;
        m_previousCharacter = character;
    }

    m_previousCharacter = '\0';

	return true;
}

const std::vector<FontVertex>& Borongui::TextLayout::getVertices() const {
    return m_vertices;
}

const std::vector<uint32_t>& Borongui::TextLayout::getIndices() const {
    return m_indices;
}

std::vector<FontVertex>& Borongui::TextLayout::getVertices() {
    return m_vertices;
}

std::vector<uint32_t>& Borongui::TextLayout::getIndices() {
    return m_indices;
}
