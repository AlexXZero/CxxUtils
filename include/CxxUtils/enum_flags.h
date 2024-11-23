#ifndef CXX_UTILS_ENUM_FLAGS_H
#define CXX_UTILS_ENUM_FLAGS_H

#include <iterator>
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

    constexpr EnumFlags& clear() {
        m_value = 0;
        return *this;
    }

    constexpr EnumFlags& clear(Enum flag) {
        m_value &= ~static_cast<UnderlyingType>(flag);
        return *this;
    }

    constexpr EnumFlags& set(Enum flag) {
        m_value |= static_cast<UnderlyingType>(flag);
        return *this;
    }

    constexpr explicit operator bool() const {
        return m_value != 0;
    }

    // Iterators
    class Iterator {
    public:
        using iterator_category = std::forward_iterator_tag;
        using value_type = Enum;
        using difference_type = std::ptrdiff_t;
        using pointer = const Enum*;
        using reference = const Enum&;

        constexpr Iterator(Enum current, UnderlyingType remaining)
            : m_current(current), m_remaining(remaining) {}

        constexpr Enum operator*() const { return m_current; }

        constexpr Iterator& operator++() {
            m_remaining &= (m_remaining - 1); // Clear the lowest set bit
            UnderlyingType next_bit = m_remaining & -m_remaining; // Find the next lowest set bit
            m_current = static_cast<Enum>(next_bit);
            return *this;
        }

        constexpr Iterator operator++(int) {
            Iterator temp = *this;
            ++(*this);
            return temp;
        }

        constexpr bool operator==(const Iterator& other) const {
            return m_remaining == other.m_remaining;
        }

        constexpr bool operator!=(const Iterator& other) const {
            return m_remaining != other.m_remaining;
        }

    private:
        Enum m_current;
        UnderlyingType m_remaining;
    };

    constexpr Iterator begin() const {
        UnderlyingType first_bit = m_value & -m_value; // Isolate the lowest set bit
        return Iterator(static_cast<Enum>(first_bit), m_value);
    }

    constexpr Iterator end() const {
        return Iterator(static_cast<Enum>(0), 0); // End when no bits are set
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
