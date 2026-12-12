#pragma once

#include <string>
#include <vector>
#include <cstdint>

namespace UTF8 {
    inline std::vector<uint32_t> DecodeUTF8(const std::string& p_text) {
        std::vector<uint32_t> result{};

        for (size_t i = 0; i < p_text.size();) {
            uint32_t character = static_cast<unsigned char>(p_text[i]);

            if (character < 0x80) {
                result.push_back(character);
                i++;
            }
            else if ((character & 0xE0) == 0xC0 && i + 1 < p_text.size()) {
                character = ((character & 0x1F) << 6) | (static_cast<unsigned char>(p_text[i + 1]) & 0x3F);
                i += 2;
                result.push_back(character);
            }
            else if ((character & 0xF0) == 0xE0 && i + 2 < p_text.size()) {
                character = ((character & 0x0F) << 12) | ((static_cast<unsigned char>(p_text[i + 1]) & 0x3F) << 6) | (static_cast<unsigned char>(p_text[i + 2]) & 0x3F);
                i += 3;
                result.push_back(character);
            }
            else if ((character & 0xF8) == 0xF0 && i + 3 < p_text.size()) {
                character = ((character & 0x07) << 18) | ((static_cast<unsigned char>(p_text[i + 1]) & 0x3F) << 12) | ((static_cast<unsigned char>(p_text[i + 2]) & 0x3F) << 6) | (static_cast<unsigned char>(p_text[i + 3]) & 0x3F);
                i += 4;
                result.push_back(character);
            }
            else {
                result.push_back('?');
                i++;
            }
        }

        return result;
    }
} //You dont understand this shit, me neither i just copied somewhere from internet :D