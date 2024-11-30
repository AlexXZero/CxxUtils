#ifndef CXX_UTILS_FORMAT_H
#define CXX_UTILS_FORMAT_H

#include <utility>
#include <stdexcept>
#include <string_view>
#include <type_traits>
#include <cstdio>

namespace CxxUtils {

namespace FormatHelpers {

// Safe version of snprintf which throw exception on error
template<typename... Args>
std::size_t snprintf(char* buf, std::size_t size, const char *fmt, Args&&... args) {
    auto requiredSize = std::snprintf(buf, size, fmt, std::forward<Args>(args)...);
    if (requiredSize < 0) {
        throw std::runtime_error("CxxUtils::FormatHelpers::snprintf: failed due to invalid format or encoding issue");
    }
    return static_cast<std::size_t>(requiredSize);
}

template<std::size_t cBufferSize = 1024>
class FastStackBuffer {
public:
    template<typename... Args>
    FastStackBuffer& append(Args&&... format) {
        if (m_currentPos < cBufferSize - 1) {
            m_currentPos += snprintf(m_buffer + m_currentPos, cBufferSize - m_currentPos, std::forward<Args>(format)...);
            if (m_currentPos >= cBufferSize)
            {
                m_currentPos = cBufferSize - 1;
            }
        }
        return *this;
    }

    // Usually it works the same as append(), but in case of buffer overflow it places
    // finalize string at the end of buffer even if it overrides previously added data
    template<typename... Args>
    FastStackBuffer& finalize(Args&&... format) {
        auto requiredSize = snprintf(m_buffer + m_currentPos, cBufferSize - m_currentPos, std::forward<Args>(format)...);
        if (m_currentPos + requiredSize < cBufferSize) {
            m_currentPos += requiredSize;
            return *this;
        } else {
            m_currentPos = cBufferSize - (requiredSize + 1);
        }
        return append(std::forward<Args>(format)...);
    }

    const char* c_str() const noexcept { return m_buffer; }
    operator std::string_view() const noexcept { return std::string_view(m_buffer, m_currentPos); }

private:
    char m_buffer[cBufferSize];
    size_t m_currentPos = 0;
};

}

template<class Storage = FormatHelpers::FastStackBuffer<>>
class Format {
public:
    template<typename... Args>
    Format(Args&&... format) noexcept {
        append(std::forward<Args>(format)...);
    }

    template <typename T>
    Format& operator<<(const T& value) {
        if constexpr (std::is_integral<T>::value) {
            append("%lld", static_cast<long long>(value));
        } else if constexpr (std::is_floating_point<T>::value) {
            append("%lf", static_cast<double>(value));
        } else if constexpr (std::is_same_v<T, char*>) {
            append("%s", value);
        } else if constexpr (std::is_convertible<T, std::string_view>::value) {
            std::string_view string(value);
            append("%.*s", static_cast<int>(string.size()), string.data());
        } else {
            const auto string = std::to_string(value);
            append("%s", string.c_str());
        }
        return *this;
    }

    constexpr Format& append() noexcept { return *this; }

    template<typename FormatString, typename... Args>
    Format& append(FormatString&& format, Args&&... args) {
        if constexpr (std::is_same<typename std::remove_cv<typename std::remove_reference<FormatString>::type>::type, std::string>::value) {
            return append(format.c_str(), std::forward<Args>(args)...);
        } else if constexpr (isFastStackBuffer<Storage>::value) {
            m_buffer.append(std::forward<FormatString>(format), std::forward<Args>(args)...);
        } else { // std::string or another compatible storage
            char buf[1024];
            auto requiredSize = FormatHelpers::snprintf(buf, sizeof(buf), std::forward<FormatString>(format), std::forward<Args>(args)...);
            if (requiredSize < sizeof(buf)) {
                m_buffer += buf;
            } else {
                char buf[requiredSize + 1];
                FormatHelpers::snprintf(buf, sizeof(buf), std::forward<FormatString>(format), std::forward<Args>(args)...);
                m_buffer += buf;
            }
        }
        return *this;
    }

    template<typename... Args>
    Format& finalize(Args&&... format) {
        if constexpr (sizeof...(format) > 0 && isFastStackBuffer<Storage>::value) {
            m_buffer.finalize(std::forward<Args>(format)...);
            return *this;
        }
        return append(std::forward<Args>(format)...);
    }

    const char* c_str() const { return m_buffer.c_str(); }
    operator std::string_view() const { return m_buffer; }

private:
    // Helper to check if a type is FastStackBuffer
    template <typename U>
    struct isFastStackBuffer : std::false_type {};

    template <std::size_t N>
    struct isFastStackBuffer<FormatHelpers::FastStackBuffer<N>> : std::true_type {};

private:
    Storage m_buffer;
};

}

#endif /* CXX_UTILS_FORMAT_H */
