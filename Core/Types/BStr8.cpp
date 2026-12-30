#include "BStr8.h"

#include <unordered_set>

#include "Logger/Logger.h"

#include "BoronPlatform.h"

static const std::unordered_set<std::string_view> knownExtensions = {
    "txt", "json", "xml", "csv", "yaml", "yml", "ini", "cfg", "md",
    "png", "jpg", "jpeg", "bmp", "tga", "gif", "webp", "dds", "hdr",
    "wav", "mp3", "ogg", "flac",
    "obj", "fbx", "gltf", "glb", "glsl", "hlsl", "spv",
    "cpp", "h", "c", "hpp", "zip", "tar", "gz", "7z",
    "bge"
};

BoronCore::BStr8::BStr8(const BU8* data, BUSize len) : m_length(0), m_capacity(0), m_data(nullptr) {
    if (data && len > 0) {
        reserve(len);
        std::memcpy(m_data, data, len);
        m_length = len;
        m_data[m_length] = '\0';
    }
}

BoronCore::BStr8::BStr8(const std::filesystem::path& p_path) : m_length(0), m_capacity(0), m_data(nullptr) {
    std::basic_string<char8_t, std::char_traits<char8_t>, std::allocator<char8_t>> u8_str = p_path.u8string();

    if (u8_str.empty()) {
        return;
    }

    m_length = static_cast<BUSize>(u8_str.size());
    m_capacity = m_length;
    m_data = new BU8[m_capacity + 1];

    std::memcpy(m_data, u8_str.data(), m_length);
    m_data[m_length] = '\0';
}


BoronCore::BStr8::BStr8(const BStr8& p_other) : m_length(0), m_capacity(0), m_data(nullptr) {
    if (p_other.m_length > 0) {
        reserve(p_other.m_length);
        std::memcpy(m_data, p_other.m_data, p_other.m_length);
        m_length = p_other.m_length;
        m_data[m_length] = '\0';
    }
}

BoronCore::BStr8::BStr8(BStr8&& p_other) noexcept
: m_length(p_other.m_length), m_capacity(p_other.m_capacity), m_data(p_other.m_data) {
    p_other.m_data = nullptr;
    p_other.m_length = 0;
    p_other.m_capacity = 0;
}

BoronCore::BStr8::~BStr8() {
    delete[] m_data;
}

BoronCore::BStr8& BoronCore::BStr8::operator=(const BStr8& p_other) {
    if (this != &p_other) [[likely]] {
        clear();

        if (p_other.m_length > 0) {
            reserve(p_other.m_length);
            std::memcpy(m_data, p_other.m_data, p_other.m_length);
            m_length = p_other.m_length;
            m_data[m_length] = '\0';
        }
    }

    return *this;
}

BoronCore::BStr8& BoronCore::BStr8::operator=(const char* p_other) {
    if (p_other == nullptr) {
        delete[] m_data;
        m_data = nullptr;
        m_capacity = 0;
        return *this;
    }

    if (reinterpret_cast<const char*>(m_data) == p_other) {
        return *this;
    }

    delete[] m_data;

    BUSize length = std::strlen(p_other);
    m_data = new BU8[length + 1];
    std::memcpy(m_data, p_other, length + 1);
    m_capacity = length;

    return *this;
}

BoronCore::BStr8 BoronCore::BStr8::operator/(const BStr8& p_other) const {
    if (m_length == 0) {
        return p_other;
    }

    if (p_other.m_length == 0) {
        return *this;
    }

    bool has_slash = (m_data[m_length - 1] == platform_slash || p_other.m_data[0] == platform_slash);
    BUSize new_len = m_length + p_other.m_length + (has_slash ? 0 : 1);

    BStr8 result{};
    delete[] result.m_data;
    result.m_length = new_len;
    result.m_data = new BU8[new_len + 1];

    std::memcpy(result.m_data, m_data, m_length);
    BUSize offset = m_length;

    if (!has_slash) {
        result.m_data[offset++] = platform_slash;
    }

    std::memcpy(result.m_data + offset, p_other.m_data, p_other.m_length + 1);

    return result;
}

const BU8* BoronCore::BStr8::getData() const {
    return m_data;
}

BUSize BoronCore::BStr8::getLength() const {
    return m_length;
}

BUSize BoronCore::BStr8::getCapacity() const {
    return m_capacity;
}

bool BoronCore::BStr8::isEmpty() const { 
    return m_length == 0;
}

void BoronCore::BStr8::reserve(BUSize p_newCapacity) {
    if (p_newCapacity <= m_capacity) {
        return;
    }

    BU8* newData = new BU8[p_newCapacity + 1];

    if (m_data) {
        std::memcpy(newData, m_data, m_length);
        delete[] m_data;
    }

    m_data = newData;
    m_capacity = p_newCapacity;
    m_data[m_length] = '\0';
}

void BoronCore::BStr8::append(BU8 p_char, BUSize p_times) {
    if (p_times == 0) [[unlikely]] {
        CreateWarning("Dont call append with p_times = 0");
        return;
    }

    const BUSize newLength = m_length + p_times;
    if (newLength > m_capacity) {
        BUSize newCap = (m_capacity == 0) ? 16 : m_capacity * 2;

        if (newCap < newLength) {
            newCap = newLength;
        }

        reserve(newCap);
    }

    std::memset(m_data + m_length, p_char, p_times);
    m_length = newLength;
    m_data[m_length] = '\0';
}

const char* BoronCore::BStr8::c_str() const {
    return m_data ? reinterpret_cast<const char*>(m_data) : "";
}

bool BoronCore::BStr8::starts_with(const BStr8& p_prefix) const {
    if (p_prefix.m_length > m_length) {
        return false;
    }

    return p_prefix.m_length == 0 || std::memcmp(m_data, p_prefix.m_data, p_prefix.m_length) == 0;
}

bool BoronCore::BStr8::ends_with(const BStr8& p_suffix) const {
    if (p_suffix.m_length > m_length) {
        return false;
    }

    return p_suffix.m_length == 0 || std::memcmp(m_data + (m_length - p_suffix.m_length), p_suffix.m_data, p_suffix.m_length) == 0;
}

bool BoronCore::BStr8::starts_with(BU8 p_char) const {
    return m_length > 0 && m_data[0] == p_char;
}

bool BoronCore::BStr8::ends_with(BU8 p_char) const {
    return m_length > 0 && m_data[m_length] == p_char;
}

std::vector<BoronCore::BStr8> BoronCore::BStr8::split(BU8 p_delimiter) const {
    std::vector<BStr8> result{};

    if (m_length == 0) {
        return result;
    }

    BUSize start = 0;
    for (BUSize i = 0; i <= m_length; ++i) {
        if (i == m_length || m_data[i] == p_delimiter) {
            result.emplace_back(m_data + start, i - start);
            start = i + 1;
        }
    }

    return result;
}

bool BoronCore::BStr8::isFileExtansion(const BStr8& p_string) const {
    return knownExtensions.find(p_string.c_str()) != knownExtensions.end();
}

BUSize BoronCore::BStr8::find(BU8 p_char, BUSize p_start) const {
    if (p_start >= m_length || !m_data) {
        return npos;
    }
    for (BUSize i = p_start; i < m_length; ++i) {
        if (m_data[i] == p_char) {
            return i;
        }
    }
    return npos;
}

BUSize BoronCore::BStr8::rfind(BU8 p_char) const {
    if (m_length == 0 || !m_data) {
        return npos;
    }

    for (BUSize i = m_length; i > 0; --i) {
        if (m_data[i - 1] == p_char) {
            return i - 1;
        }
    }
    return npos;
}


BoronCore::BStr8 BoronCore::BStr8::getFileExtansion() const {
    BStr8 result = "";

    for (const std::vector<BoronCore::BStr8>::iterator::value_type& dotWord : split('.')) {
        if (isFileExtansion(dotWord)) {
            result = dotWord;
            break;
        }
    }

    return result;
}

void BoronCore::BStr8::clear() {
    m_length = 0;
    if (m_data) {
        m_data[0] = '\0';
    }
}

bool BoronCore::BStr8::equals(const BStr8& p_other) const {
    if (m_length != p_other.m_length) {
        return false;
    }

    if (m_data == p_other.m_data) {
        return true;
    }

    return std::memcmp(m_data, p_other.m_data, m_length) == 0;
}

bool BoronCore::BStr8::operator==(const BStr8& p_other) const {
    return equals(p_other);
}

bool BoronCore::BStr8::operator!=(const BStr8& p_other) const {
    return !equals(p_other);
}

BoronCore::BStr8 BoronCore::BStr8::Slice(BUSize p_start, BUSize p_count) const {
    if (p_start > m_length) [[unlikely]] {
        CreateWarning("Dont call Slice if the start is bigger then m_length");
        return BStr8();
    }

    if (p_start == m_length || p_count == 0) {
        return BStr8();
    }

    const BUSize maxCount = m_length - p_start;
    return BStr8(m_data + p_start, (p_count < maxCount) ? p_count : maxCount);
}


BU8 BoronCore::BStr8::operator[](BUSize p_index) const {
    return m_data[p_index];
}

const BU8* BoronCore::BStr8::getChar(BUSize p_index) const {
    if (p_index < m_length) [[likely]] {
        return &m_data[p_index];
    }

    CreateError("Out of bounds");
    std::exit(134);

    return nullptr;
}
