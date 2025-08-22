#ifndef CXX_UTILS_SAFE_INT_H
#define CXX_UTILS_SAFE_INT_H

#include "logger.h"
#include <algorithm>
#include <limits>
#include <cassert>
#include <cmath>

namespace CxxUtils {

/**
 * @brief Strongly typed integer wrapper with runtime overflow/underflow checks.
 *
 * @tparam T Underlying integer type (must be integral)
 *
 * Use SafeInt<T> to prevent accidental overflows or underflows in arithmetic.
 * Checks are performed at runtime. On failure, `assert` is triggered in debug mode
 * and std::overflow_error is thrown in release builds.
 *
 * Example:
 * @code
 * using Money = SafeInt<std::size_t>;
 * using Mass = SafeInt<std::size_t>;
 *
 * Money price = 100;
 * Money cost = price * 50; // Checked multiplication
 * @endcode
 */
template<typename T>
class SafeInt {
    static_assert(std::is_integral<T>::value, "SafeInt<T> requires an integral type");

public:
    template<typename U, typename = std::enable_if_t<std::is_integral<U>::value>>
    constexpr SafeInt(U value = 0) noexcept : m_value(static_cast<T>(value)) {
        if constexpr (std::is_unsigned<T>::value) {
            if constexpr (std::is_signed<U>::value) {
                if (value < 0) fail_check(__PRETTY_FUNCTION__, "negative value passed");
                if (static_cast<std::make_unsigned_t<U>>(value) > std::numeric_limits<T>::max()) fail_check(__PRETTY_FUNCTION__, "out of range value passed");
            } else {
                if (value > std::numeric_limits<T>::max()) fail_check(__PRETTY_FUNCTION__, "out of range value passed");
            }
        } else { // T is signed
            if constexpr (std::is_signed<U>::value) {
                if (value < std::numeric_limits<T>::min() || value > std::numeric_limits<T>::max()) fail_check(__PRETTY_FUNCTION__, "out of range value passed");
            } else {
                if (value > static_cast<std::make_unsigned_t<T>>(std::numeric_limits<T>::max())) fail_check(__PRETTY_FUNCTION__, "out of range value passed");
            }
        }
    }

    // Explicit constructor for floating-point types
    template<typename F, typename = std::enable_if_t<std::is_floating_point<F>::value>, typename = void>
    explicit constexpr SafeInt(F value) : m_value(0) {
        // Check for NaN and infinity first
        if (!std::isfinite(value)) {
            fail_check(__PRETTY_FUNCTION__, "non-finite value passed (NaN or infinity)");
        }

        // Round to nearest integer
        F rounded = std::round(value);

        // Check if the rounded value is within the representable range of T
        if constexpr (std::is_unsigned<T>::value) {
            // For unsigned T, value must be non-negative and not exceed max
            if (rounded < 0) {
                fail_check(__PRETTY_FUNCTION__, "negative value passed");
            }
            if (rounded > static_cast<F>(std::numeric_limits<T>::max())) {
                fail_check(__PRETTY_FUNCTION__, "out of range value passed");
            }
        } else {
            // For signed T, check both min and max bounds
            if (rounded < static_cast<F>(std::numeric_limits<T>::min()) ||
                rounded > static_cast<F>(std::numeric_limits<T>::max())) {
                fail_check(__PRETTY_FUNCTION__, "out of range value passed");
            }
        }

#if 0
        // Additional check: ensure the rounded value doesn't exceed the precision of F
        // This prevents issues with very large floating-point numbers that might lose precision
        if (std::abs(value - rounded) > std::numeric_limits<F>::epsilon() * std::abs(value)) {
            // This might indicate the value was too large to represent precisely
            // You could choose to be more permissive or stricter here
        }
#endif

        m_value = static_cast<T>(rounded);
    }

    constexpr T value() const noexcept { return m_value; }

    // Generic explicit conversion operator for any type that T is convertible to
    template<typename U, typename = std::enable_if_t<std::is_convertible_v<T, U>>>
    constexpr explicit operator U() const { return static_cast<U>(m_value); }

    // ================================
    // Arithmetic operators
    // ================================
    constexpr SafeInt operator+(SafeInt rhs) const {
        check_add(m_value, rhs.m_value);
        return SafeInt(static_cast<T>(m_value + rhs.m_value));
    }

    constexpr SafeInt operator-(SafeInt rhs) const {
        check_sub(m_value, rhs.m_value);
        return SafeInt(static_cast<T>(m_value - rhs.m_value));
    }

    constexpr SafeInt operator*(SafeInt rhs) const {
        check_mul(m_value, rhs.m_value);
        return SafeInt(static_cast<T>(m_value * rhs.m_value));
    }

    constexpr SafeInt operator/(SafeInt rhs) const {
        check_div(m_value, rhs.m_value);
        return SafeInt(static_cast<T>(m_value / rhs.m_value));
    }

    constexpr SafeInt operator%(SafeInt rhs) const {
        check_div(m_value, rhs.m_value);
        return SafeInt(static_cast<T>(m_value % rhs.m_value));
    }

    // Compound assignment
    constexpr SafeInt& operator+=(SafeInt rhs) {
        check_add(m_value, rhs.m_value);
        m_value = static_cast<T>(m_value + rhs.m_value);
        return *this;
    }

    constexpr SafeInt& operator-=(SafeInt rhs) {
        check_sub(m_value, rhs.m_value);
        m_value = static_cast<T>(m_value - rhs.m_value);
        return *this;
    }

    constexpr SafeInt& operator*=(SafeInt rhs) {
        check_mul(m_value, rhs.m_value);
        m_value = static_cast<T>(m_value * rhs.m_value);
        return *this;
    }

    constexpr SafeInt& operator/=(SafeInt rhs) {
        check_div(m_value, rhs.m_value);
        m_value = static_cast<T>(m_value / rhs.m_value);
        return *this;
    }

    constexpr SafeInt& operator%=(SafeInt rhs) {
        check_div(m_value, rhs.m_value);
        m_value = static_cast<T>(m_value % rhs.m_value);
        return *this;
    }

    // ================================
    // Comparison operators
    // ================================
    constexpr bool operator==(SafeInt rhs) const noexcept { return m_value == rhs.m_value; }
    constexpr bool operator!=(SafeInt rhs) const noexcept { return m_value != rhs.m_value; }
    constexpr bool operator<(SafeInt rhs) const noexcept { return m_value < rhs.m_value; }
    constexpr bool operator<=(SafeInt rhs) const noexcept { return m_value <= rhs.m_value; }
    constexpr bool operator>(SafeInt rhs) const noexcept { return m_value > rhs.m_value; }
    constexpr bool operator>=(SafeInt rhs) const noexcept { return m_value >= rhs.m_value; }

private:
    // ================================
    // Overflow/underflow checks
    // ================================
    static constexpr void fail_check(const char* function, const char* error) {
        LogError() << function << ": " << error;
        assert(false && "SafeInt overflow/underflow detected");
#ifndef NDEBUG
        throw std::overflow_error(std::string(function) + ": " + error);
#endif
    }

    static constexpr void check_add(T a, T b) {
        if constexpr (std::is_signed<T>::value) {
            if ((b > 0 && a > std::numeric_limits<T>::max() - b) ||
                (b < 0 && a < std::numeric_limits<T>::min() - b)) {
                fail_check(__PRETTY_FUNCTION__, "overflow detected");
            }
        } else {
            if (a > std::numeric_limits<T>::max() - b) {
                fail_check(__PRETTY_FUNCTION__, "overflow detected");
            }
        }
    }

    static constexpr void check_sub(T a, T b) {
        if constexpr (std::is_signed<T>::value) {
            if ((b < 0 && a > std::numeric_limits<T>::max() + b) ||
                (b > 0 && a < std::numeric_limits<T>::min() + b)) {
                fail_check(__PRETTY_FUNCTION__, "underflow detected");
            }
        } else {
            if (a < b) {
                fail_check(__PRETTY_FUNCTION__, "underflow detected");
            }
        }
    }

    static constexpr void check_mul(T a, T b) {
        if constexpr (std::is_signed<T>::value) {
            if (a > 0 && b > 0 && a > std::numeric_limits<T>::max() / b) fail_check(__PRETTY_FUNCTION__, "overflow detected");
            if (a > 0 && b < 0 && b < std::numeric_limits<T>::min() / a) fail_check(__PRETTY_FUNCTION__, "overflow detected");
            if (a < 0 && b > 0 && a < std::numeric_limits<T>::min() / b) fail_check(__PRETTY_FUNCTION__, "overflow detected");
            if (a < 0 && b < 0 && a < std::numeric_limits<T>::max() / b) fail_check(__PRETTY_FUNCTION__, "overflow detected");
        } else {
            if (b != 0 && a > std::numeric_limits<T>::max() / b) {
                fail_check(__PRETTY_FUNCTION__, "overflow detected");
            }
        }
    }

    static constexpr void check_div(T a, T b) {
        if (b == 0) fail_check(__PRETTY_FUNCTION__, "division by zero detected");
        if constexpr (std::is_signed<T>::value) {
            if (a == std::numeric_limits<T>::min() && b == -1) fail_check(__PRETTY_FUNCTION__, "overflow detected");
        }
    }

    friend std::ostream& operator<<(std::ostream& os, const SafeInt& v) {
        return os << v.m_value;
    }

private:
    T m_value;
};

}

namespace std {

/**
 * @brief Specialization of std::numeric_limits for CxxUtils::SafeInt<T>.
 *
 * This is fully standard-compliant because SafeInt<T> is a user-defined type.
 * It forwards all numeric limits to the underlying type T, ensuring consistent behavior
 * with normal integral types.
 */
template<typename T>
class numeric_limits<CxxUtils::SafeInt<T>> {
public:
    static constexpr bool is_specialized = true;

    static constexpr CxxUtils::SafeInt<T> min() noexcept { return std::numeric_limits<T>::min(); }
    static constexpr CxxUtils::SafeInt<T> max() noexcept { return std::numeric_limits<T>::max(); }
    static constexpr CxxUtils::SafeInt<T> lowest() noexcept { return std::numeric_limits<T>::lowest(); }

    static constexpr bool is_signed                 = std::numeric_limits<T>::is_signed;
    static constexpr bool is_integer                = std::numeric_limits<T>::is_integer;
    static constexpr bool is_exact                  = std::numeric_limits<T>::is_exact;
    static constexpr bool has_infinity              = std::numeric_limits<T>::has_infinity;
    static constexpr bool has_quiet_NaN             = std::numeric_limits<T>::has_quiet_NaN;
    static constexpr bool has_signaling_NaN         = std::numeric_limits<T>::has_signaling_NaN;
    static constexpr float_denorm_style has_denorm  = std::numeric_limits<T>::has_denorm;
    static constexpr bool is_iec559                 = std::numeric_limits<T>::is_iec559;
    static constexpr bool is_bounded                = std::numeric_limits<T>::is_bounded;
    static constexpr bool is_modulo                 = std::numeric_limits<T>::is_modulo;

    static constexpr int digits                     = std::numeric_limits<T>::digits;
    static constexpr int digits10                   = std::numeric_limits<T>::digits10;
    static constexpr int max_digits10               = std::numeric_limits<T>::max_digits10;
    static constexpr int radix                      = std::numeric_limits<T>::radix;

    static constexpr CxxUtils::SafeInt<T> epsilon() noexcept { return std::numeric_limits<T>::epsilon(); }
    static constexpr CxxUtils::SafeInt<T> round_error() noexcept { return std::numeric_limits<T>::round_error(); }
};

}

#endif // CXX_UTILS_SAFE_INT_H
