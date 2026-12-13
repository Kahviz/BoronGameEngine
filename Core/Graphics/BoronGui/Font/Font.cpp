#define STB_TRUETYPE_IMPLEMENTATION
#include "Font.h"

#include <algorithm>
#include <fstream>
#include <vector>
#include <string>
#include <iostream>

#include "Logger/Logger.h"

bool Borongui::Font::Load(const std::string& p_path) {
	m_path = p_path;
	m_isLoaded = false;

	m_glyphs.clear();
	m_atlasPixels.clear();
	m_fontData.clear();

	std::ifstream file(p_path, std::ios::binary);

	if (!file.is_open()) {
		CreateError("Cannot open file: ", p_path, " for loading the font, make sure its there");
		return false;
	}

	file.seekg(0, std::ios::end);

	std::streampos size = file.tellg();

	if (size <= 0) {
		CreateError("Font file is empty: ", p_path);
		return false;
	}

	file.seekg(0, std::ios::beg);

	m_fontData.resize(static_cast<size_t>(size));

	file.read(reinterpret_cast<char*>(m_fontData.data()), static_cast<std::streamsize>(size));

	if (!file) {
		CreateError("Failed to read the font file: ", p_path);
		file.clear();

		return false;
	}

	int fontOffset = stbtt_GetFontOffsetForIndex(m_fontData.data(), 0);

	if (fontOffset < 0) {
		CreateError("Font offset cant be: ",fontOffset);
		return false;
	}

	if (!stbtt_InitFont(&m_fontInfo, m_fontData.data(), fontOffset)) {
		CreateError("Failed to init font");
		return false;
	}

	m_scale = stbtt_ScaleForPixelHeight(&m_fontInfo, m_fontSize);

	int ascent = 0;
	int descent = 0;
	int lineGap = 0;

	stbtt_GetFontVMetrics(&m_fontInfo, &ascent, &descent, &lineGap);

	for (uint32_t c = 32; c <= 126; c++) {
		LoadCharacter(c);
	}

	for (uint32_t c = 160; c <= 255; c++) {
		LoadCharacter(c);
	}

	LoadCharacter(0x20AC);

	m_atlasPixels.resize(m_atlasSize.x * m_atlasSize.y, 0);

	int currentX = 0;
	int currentY = 0;
	int rowHeight = 0;

	const float invAtlasWidth = 1.0f / m_atlasSize.x;
	const float invAtlasHeight = 1.0f / m_atlasSize.y;

	for (auto& [character, glyph] : m_glyphs) {
		if (currentX + glyph.size.x() > m_atlasSize.x) {
			currentX = 0;
			currentY += rowHeight + 1;
			rowHeight = 0;
		}

		if (currentY + glyph.size.y() > m_atlasSize.y) {
			CreateError("Font atlas is too small increase m_atlasWidth or m_atlasHeight");
			return false;
		}

		glyph.atlasPos = BML::Int2{ currentX,currentY };

		currentX += glyph.size.x() + 1;
		rowHeight = std::max(rowHeight, glyph.size.y());

		for (int y = 0; y < glyph.size.y(); y++) {
			for (int x = 0; x < glyph.size.x(); x++) {
				int sourceIndex = y * glyph.size.x() + x;

				int destIndex = (glyph.atlasPos.y() + y) * m_atlasSize.x + (glyph.atlasPos.x() + x);

				m_atlasPixels[destIndex] = glyph.bitmap[sourceIndex];
			}
		}

		glyph.uv1.set(glyph.atlasPos.x()* invAtlasWidth, glyph.atlasPos.y()* invAtlasHeight);
		glyph.uv2.set((glyph.atlasPos.x() + glyph.size.x())* invAtlasWidth, (glyph.atlasPos.y() + glyph.size.y())* invAtlasHeight);
	}

    m_isLoaded = true;
	return true;
}

void Borongui::Font::LoadCharacter(const uint32_t& p_character) {
	if (stbtt_FindGlyphIndex(&m_fontInfo, p_character) == 0) {
		CreateError("Font does not contain glyph: ", p_character);
		return;
	}

	int advanceWidth = 0;
	int leftSideBearing = 0;

	int width = 0;
	int height = 0;
	int xOffset = 0;
	int yOffset = 0;

	stbtt_GetCodepointHMetrics(&m_fontInfo, p_character, &advanceWidth, &leftSideBearing);

	unsigned char* bitmap = stbtt_GetCodepointBitmap(&m_fontInfo, m_scale, m_scale, p_character, &width, &height, &xOffset, &yOffset);

	Glyph glyph{};

	if (width > 0 && height > 0 && bitmap) {
		glyph.bitmap.assign(bitmap, bitmap + (width * height));
	}

	glyph.advanceWidth = advanceWidth * m_scale;
	glyph.size = BML::Int2{ width, height };
	glyph.leftSideBearing = leftSideBearing * m_scale;
	glyph.offset = BML::Int2{ xOffset, yOffset };

	m_glyphs.emplace(p_character, std::move(glyph));

	stbtt_FreeBitmap(bitmap, nullptr);
}

void Borongui::Font::Destroy() {
	m_glyphs.clear();
	m_atlasPixels.clear();

	m_fontData = {};
	m_fontInfo = {};
	m_isLoaded = false;
}

bool Borongui::Font::isLoaded() const {
	return m_isLoaded;
}

const std::unordered_map<uint32_t, Borongui::Glyph>& Borongui::Font::getGlyphs() {
	return m_glyphs;
}

const Borongui::Glyph& Borongui::Font::getGlyph(const uint32_t& p_character) const {
	auto it = m_glyphs.find(p_character);

	if (it == m_glyphs.end()) {
		CreateError("Glyph not found: ", p_character);
	}

	return it->second;
}

int Borongui::Font::getKerning(const uint32_t& p_first, const uint32_t& p_second) const {
	return stbtt_GetCodepointKernAdvance(&m_fontInfo, p_first, p_second) * m_scale;
}

const float& Borongui::Font::getScale() const {
	return m_scale;
}

const std::string& Borongui::Font::getPath() const {
	return m_path;
}

const std::vector<unsigned char>& Borongui::Font::getFontData() const {
	return m_fontData;
}

const std::vector<unsigned char>& Borongui::Font::getAtlasPixels() const {
	return m_atlasPixels;
}

const stbtt_fontinfo& Borongui::Font::getFontInfo() const {
	return m_fontInfo;
}

const int& Borongui::Font::getFontSize() const {
	return m_fontSize;
}

void Borongui::Font::setFontSize(const int& p_newSize) {
	if (p_newSize <= 0) {
		return;
	}

	m_fontSize = p_newSize;
}

const GPUVector2& Borongui::Font::getAtlasSize() const {
	return m_atlasSize;
}