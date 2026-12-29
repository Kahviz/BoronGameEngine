#include "BStr8.h"

constexpr const BU8* BStr8::getData() const {
    return m_data;
}

constexpr BUSize BStr8::getLength() const {
    return m_length;
}

constexpr bool BStr8::isEmpty() const {
    return m_length == 0;
}

constexpr BU8 BStr8::operator[](BUSize p_index) const {
    return m_data[p_index];
}

inline bool BStr8::Equals(BStr8 p_other) const {
    if (m_length != p_other.m_length) {
        return false;
    }

    if (m_data == p_other.m_data) {
        return true;
    }

    return std::memcmp(m_data, p_other.m_data, m_length) == 0;
}

inline bool BStr8::operator==(BStr8 p_other) const {
    return Equals(p_other);
}

inline bool BStr8::operator!=(BStr8 p_other) const {
    return !Equals(p_other);
}

constexpr BStr8 BStr8::Slice(BUSize p_start, BUSize p_count) const {
    if (p_start > m_length) {
        return BStr8();
    }

    const BUSize maxCount = m_length - p_start;
    return BStr8(m_data + p_start, (p_count < maxCount) ? p_count : maxCount);
}

constexpr const BU8* BStr8::getChar(BUSize p_index) const {
    if (p_index < getLength()) {
        return &m_data[p_index];
    }

    std::cout << "Out of bounds\n";
    std::exit(134);
    return nullptr;
}

constexpr void BStr8::clear() {
    m_data = {};
    m_length = 0;
}