#pragma once

#include <iostream>
#include <string>
#include <chrono>
#include <cstring>

#include "BoronTypes.h"

class BStr8 {
public:
    constexpr BStr8() : m_data(nullptr), m_length(0) {}
    constexpr BStr8(const BU8* data, BUSize len) : m_data(data), m_length(len) {}

    template <BUSize N>
    constexpr BStr8(const char(&lit)[N]) : m_data((const BU8*)lit), m_length(N - 1) {}

    constexpr const BU8* getData() const;

    constexpr BUSize getLength() const;
    constexpr bool isEmpty() const;

    constexpr BU8 operator[](BUSize p_index) const;

    inline bool Equals(BStr8 p_other) const;

    inline bool operator==(BStr8 p_other) const;
    inline bool operator!=(BStr8 p_other) const;

    constexpr BStr8 Slice(BUSize p_start, BUSize p_count) const;

    //safer option of operator[]
    constexpr const BU8* getChar(BUSize p_index) const;

    constexpr void clear();
private:
    BUSize m_length;
    const BU8* m_data;
};