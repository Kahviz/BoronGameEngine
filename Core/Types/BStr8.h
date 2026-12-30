#pragma once

#include <cstring>
#include <cstdlib>

#include <vector>

#include <filesystem>

#include "BoronTypes.h"

static constexpr BUSize npos = static_cast<BUSize>(-1);

namespace BoronCore {
class BStr8 {
public:
    BStr8() : m_length(0), m_capacity(0), m_data(nullptr) {}
    BStr8(const BU8* data, BUSize len);
    BStr8(const std::filesystem::path& p_path);

    template <BUSize N>
    BStr8(const char(&lit)[N]) : BStr8(reinterpret_cast<const BU8*>(lit), N - 1) {}

    ~BStr8();
    BStr8(const BStr8& p_other);
    BStr8(BStr8&& p_other) noexcept;
    BStr8& operator=(const BStr8& p_other);
    BStr8& operator=(const char* p_other);
    BStr8 operator/(const BStr8& p_other) const;

    [[nodiscard]] const BU8* getData() const;
    [[nodiscard]] BUSize getLength() const;
    [[nodiscard]] BUSize getCapacity() const;
    [[nodiscard]] bool isEmpty() const;

    BU8 operator[](BUSize p_index) const;
    [[nodiscard]] const BU8* getChar(BUSize p_index) const;

    [[nodiscard]] bool equals(const BStr8& p_other) const;
    bool operator==(const BStr8& p_other) const;
    bool operator!=(const BStr8& p_other) const;

    BStr8 Slice(BUSize p_start, BUSize p_count) const;

    void reserve(BUSize p_newCapacity);
    void clear();
    void append(BU8 p_char, BUSize p_times = 1);

    const char* c_str() const;

    [[nodiscard]] bool starts_with(const BStr8& p_prefix) const;
    [[nodiscard]] bool ends_with(const BStr8& p_prefix) const;

    [[nodiscard]] bool starts_with(BU8 p_char) const;
    [[nodiscard]] bool ends_with(BU8 p_char) const;

    [[nodiscard]] std::vector<BStr8> split(BU8 p_delimiter = ' ') const;

    [[nodiscard]] BStr8 getFileExtansion() const;
    [[nodiscard]] bool isFileExtansion(const BStr8& p_string) const;

    [[nodiscard]] BUSize find(BU8 p_char, BUSize p_start = 0) const;
    [[nodiscard]] BUSize rfind(BU8 p_char) const;
private:
    BUSize m_length{};
    BUSize m_capacity{};
    BU8* m_data{};
};
}