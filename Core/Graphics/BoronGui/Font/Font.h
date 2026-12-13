#pragma once

#include <string>
#include <vector>
#include <unordered_map>
#include <memory>

#include <stb_truetype.h>

#include "BoronMathLibrary.h"

namespace Borongui {
    struct Glyph {
        BML::Int2 size = { 0,0 };

        BML::Int2 offset = { 0,0 };

        float advanceWidth = 0.0f;
        float leftSideBearing = 0.0f;

        BML::Int2 atlasPos = { 0,0 };

        //UV
        BML::Vec2 uv1 = { 0,0 };
        BML::Vec2 uv2 = { 0,0 };

        std::vector<unsigned char> bitmap;
    };

    class Font {
    public:
        bool Load(const std::string& p_path); 
        void LoadCharacter(const uint32_t& p_character);

        void Destroy();

        bool isLoaded() const;

        const std::unordered_map<uint32_t, Glyph>& getGlyphs();

        const std::vector<unsigned char>& getFontData() const;
        const std::vector<unsigned char>& getAtlasPixels() const;

        const stbtt_fontinfo& getFontInfo() const;
        const GPUVector2& getAtlasSize() const;

        const Borongui::Glyph& getGlyph(const uint32_t& p_character) const;

        int getKerning(const uint32_t& p_first, const uint32_t& p_second) const;
        const int& getFontSize() const;

        void setFontSize(const int& p_newSize);

        const float& getScale() const;

        const std::string& getPath() const;
    private:
        std::unordered_map<uint32_t, Glyph> m_glyphs{};
        
        std::vector<unsigned char> m_fontData{};
        std::vector<unsigned char> m_atlasPixels{};

        stbtt_fontinfo m_fontInfo{};

        int m_fontSize = 20;
        float m_scale = 0;
        bool m_isLoaded = false;

        GPUVector2 m_atlasSize{ 1024,1024 };

        std::string m_path{};
    };
};