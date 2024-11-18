#ifndef CXX_UTILS_ENUM_FLAGS_H
#define CXX_UTILS_ENUM_FLAGS_H

#include <type_traits>

namespace CxxUtils {

template <typename Enum>
class EnumFlags {
    static_assert(std::is_enum<Enum>::value, "EnumFlags can only be used with enum types");

    using UnderlyingType = typename std::underlying_type<Enum>::type;

public:
    constexpr EnumFlags() noexcept : m_value(0) {}
    constexpr EnumFlags(const EnumFlags& other) = default;
    constexpr EnumFlags(Enum flag) noexcept : m_value(static_cast<UnderlyingType>(flag)) {}
    constexpr EnumFlags(std::initializer_list<Enum> flags) noexcept : m_value(0) {
        for (Enum flag : flags) {
            m_value |= static_cast<UnderlyingType>(flag);
        }
    }

    constexpr EnumFlags& operator=(Enum flag) {
        m_value = static_cast<UnderlyingType>(flag);
        return *this;
    }

    constexpr EnumFlags& operator=(const EnumFlags& other) = default;

    // Bitwise OR
    constexpr EnumFlags operator|(Enum flag) const {
        return EnumFlags(m_value | static_cast<UnderlyingType>(flag));
    }

    constexpr EnumFlags operator|(EnumFlags other) const {
        return EnumFlags(m_value | other.m_value);
    }

    constexpr EnumFlags& operator|=(Enum flag) {
        m_value |= static_cast<UnderlyingType>(flag);
        return *this;
    }

    constexpr EnumFlags& operator|=(EnumFlags other) {
        m_value |= other.m_value;
        return *this;
    }

    // Bitwise AND
    constexpr EnumFlags operator&(Enum flag) const {
        return EnumFlags(m_value & static_cast<UnderlyingType>(flag));
    }

    constexpr EnumFlags operator&(EnumFlags other) const {
        return EnumFlags(m_value & other.m_value);
    }

    constexpr EnumFlags& operator&=(Enum flag) {
        m_value &= static_cast<UnderlyingType>(flag);
        return *this;
    }

    constexpr EnumFlags& operator&=(EnumFlags other) {
        m_value &= other.m_value;
        return *this;
    }

    // Bitwise NOT
    constexpr EnumFlags operator~() const {
        return EnumFlags(~m_value);
    }

    // Equality Operators
    constexpr bool operator==(EnumFlags other) const {
        return m_value == other.m_value;
    }

    constexpr bool operator!=(EnumFlags other) const {
        return m_value != other.m_value;
    }

    // Utility Functions
    constexpr bool contains(Enum flag) const {
        return (m_value & static_cast<UnderlyingType>(flag)) != 0;
    }

    constexpr UnderlyingType value() const {
        return m_value;
    }

    constexpr void clear() {
        m_value = 0;
    }

    constexpr explicit operator bool() const {
        return m_value != 0;
    }

private:
    explicit EnumFlags(UnderlyingType value) : m_value(value) {}

    UnderlyingType m_value;
};

template <typename Enum>
constexpr EnumFlags<Enum> operator|(Enum lhs, EnumFlags<Enum> rhs) {
    return rhs |= lhs;
}

template <typename Enum>
constexpr EnumFlags<Enum> operator&(Enum lhs, EnumFlags<Enum> rhs) {
    return rhs &= lhs;
}

template <typename Enum>
constexpr bool operator==(Enum lhs, EnumFlags<Enum> rhs) {
    return rhs == EnumFlags<Enum>{lhs};
}

template <typename Enum>
constexpr bool operator!=(Enum lhs, EnumFlags<Enum> rhs) {
    return rhs != EnumFlags<Enum>{lhs};
}

}

#endif // CXX_UTILS_ENUM_FLAGS_H
