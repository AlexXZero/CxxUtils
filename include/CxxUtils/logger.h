#ifndef CXX_UTILS_LOGGER_H
#define CXX_UTILS_LOGGER_H

#include "format.h"
#include <iostream>
#include <cassert>
#include <ctime>

// TODO: add ability to print logging into custom output stream (i.e. not only std::cerr)

namespace CxxUtils {

enum class LogLevel {
    Off     = 0,
    Panic   = 5,
    Error   = 10,
    Warning = 15,
    Info    = 20,
    Debug   = 25,
    Trace   = 30,
};

// TODO: dynamic changing debug level (global, per file, per function, per debugEntry using line)
#ifdef CXX_UTILS_LOGGING_LEVEL
constexpr LogLevel cDebugLevel = CXX_UTILS_LOGGING_LEVEL;
#elif defined(NDEBUG)
constexpr LogLevel cDebugLevel = CxxUtils::LogLevel::Error;
#else
constexpr LogLevel cDebugLevel = CxxUtils::LogLevel::Warning;
#endif


template<LogLevel logLevel>
class Logger {
    static_assert(logLevel != LogLevel::Off);
public:
    /**
     * @brief Constructs a Logger object with an optional timestamp and variable log components.
     *
     * This constructor initializes the logger by optionally prepending a formatted timestamp and appending
     * additional log components passed as tuples. It supports multiple log formats, including a timestamp,
     * custom tags, and file location details.
     *
     * The constructor works as follows:
     * - If a `timestamp` format is provided, it will be formatted and prepended to the log message.
     * - Additional tuples can be passed to append log components (such as log tags or function information).
     * - The log level determines whether the message is logged at all; messages below the configured level are omitted.
     *
     * @param timestamp A format string for the timestamp (default is `nullptr` if no timestamp is required).
     *                  The format should fit into a 32-byte buffer, e.g., "%Y-%m-%d %H:%M:%S ".
     * @param tuples Variadic list of tuples, each containing the components to be logged.
     *              The components are forwarded as arguments and appended to the log message.
     *
     * @note The timestamp should fit within a 32-byte buffer to prevent buffer overflow.
     *
     * @example
     *  Logger(); // No prefix
     *  Logger("%Y-%m-%d %H:%M:%S "); // Timestamp only
     *  Logger("%Y-%m-%d %H:%M:%S ", std::forward_as_tuple("[dbg] ")); // Timestamp + tag
     *  Logger("%Y-%m-%d %H:%M:%S ", std::forward_as_tuple("[%s%s\033[m] ", tagColor, tagText),
     *         std::forward_as_tuple("%s:%d: %s: ", __FILE__, __LINE__, __FUNCTION__)); // Timestamp + tag + place
     *
     * @note The constructor uses `std::apply` to unpack the tuples and append their contents to the buffer.
     */
    template <typename... Tuples>
    Logger(const char* timestamp = nullptr, [[maybe_unused]] Tuples... tuples) {
        if constexpr (logLevel <= cDebugLevel) {
            // Print log timestamp
            if (timestamp != nullptr) {
                char timeBuffer[32];
                auto time = std::time(nullptr);
                std::strftime(timeBuffer, sizeof(timeBuffer), timestamp, std::localtime(&time));
                m_buffer.append(timeBuffer);
            }

            // Print tuples
            ([&]() { std::apply([this](auto&&... packArgs) {
                    m_buffer.append(std::forward<decltype(packArgs)>(packArgs)...);
            }, tuples); }(), ...);
        }
    }

    ~Logger() {
        if constexpr (logLevel <= cDebugLevel) {
            // Add new line character at the end
            m_buffer.finalize("\n");

            // Single operator<< usage guarantee avoiding issue of mixing line with other threads' output
            std::cerr << std::string_view(m_buffer);
        }
    }

    template <typename T>
    Logger& operator<<(const T& value) {
        if constexpr (logLevel <= cDebugLevel) {
            if constexpr (std::is_integral<T>::value) {
                m_buffer.append("%lld", static_cast<long long>(value));
            } else if constexpr (std::is_floating_point<T>::value) {
                m_buffer.append("%lf", static_cast<double>(value));
            } else if constexpr (std::is_constructible<std::string_view, T>::value) {
                std::string_view string(value);
                m_buffer.append("%.*s", static_cast<int>(string.size()), string.data());
            } else {
                m_buffer.append("%s", std::to_string(value).c_str());
            }
        }
        return *this;
    }

    template<typename... Args>
    Logger& append(Args... format) {
        if constexpr (logLevel <= cDebugLevel && sizeof...(format) > 0) {
            m_buffer.append(std::forward<Args>(format)...);
        }
        return *this;
    }

private:
    Format<> m_buffer;
};

#ifdef CXX_UTILS_LOGGER_USE_COLORS /* Colorize with ANSI escape sequences. */

#define CXX_UTILS_LOGGER_COLOR_RED     "\033[31m"
#define CXX_UTILS_LOGGER_COLOR_GREEN   "\033[32m"
#define CXX_UTILS_LOGGER_COLOR_YELLOW  "\033[33m"
#define CXX_UTILS_LOGGER_COLOR_BLUE    "\033[34m"
#define CXX_UTILS_LOGGER_COLOR_PURPLE  "\033[35m"
#define CXX_UTILS_LOGGER_COLOR_RESET   "\033[m"

#else

#define CXX_UTILS_LOGGER_COLOR_RED     ""
#define CXX_UTILS_LOGGER_COLOR_GREEN   ""
#define CXX_UTILS_LOGGER_COLOR_YELLOW  ""
#define CXX_UTILS_LOGGER_COLOR_BLUE    ""
#define CXX_UTILS_LOGGER_COLOR_PURPLE  ""
#define CXX_UTILS_LOGGER_COLOR_RESET   ""

#endif /* CXX_UTILS_LOGGER_COLOR */

#define CXX_UTILS_LOGGER_(tag, color, level, ...)                               \
    Logger<level>("%Y-%m-%d %H:%M:%S ",                                         \
        std::forward_as_tuple("[" color tag CXX_UTILS_LOGGER_COLOR_RESET "] "), \
        std::forward_as_tuple("%s:%d: %s: ", __FILE__, __LINE__, __PRETTY_FUNCTION__), \
        std::forward_as_tuple(__VA_ARGS__)                                      \
    )

#define LogPanic(...)   CXX_UTILS_LOGGER_(" panic ",    CXX_UTILS_LOGGER_COLOR_PURPLE,  CxxUtils::LogLevel::Panic,      __VA_ARGS__)
#define LogError(...)   CXX_UTILS_LOGGER_(" error ",    CXX_UTILS_LOGGER_COLOR_RED,     CxxUtils::LogLevel::Error,      __VA_ARGS__)
#define LogWarning(...) CXX_UTILS_LOGGER_("warning",    CXX_UTILS_LOGGER_COLOR_YELLOW,  CxxUtils::LogLevel::Warning,    __VA_ARGS__)
#define LogInfo(...)    CXX_UTILS_LOGGER_(" info  ",    CXX_UTILS_LOGGER_COLOR_GREEN,   CxxUtils::LogLevel::Info,       __VA_ARGS__)
#define LogDebug(...)   CXX_UTILS_LOGGER_(" debug ",    CXX_UTILS_LOGGER_COLOR_BLUE,    CxxUtils::LogLevel::Debug,      __VA_ARGS__)
#define LogTrace(...)   CXX_UTILS_LOGGER_(" trace ",    CXX_UTILS_LOGGER_COLOR_BLUE,    CxxUtils::LogLevel::Trace,      __VA_ARGS__)

#define LogTodo(...)    CXX_UTILS_LOGGER_(" todo  ",    CXX_UTILS_LOGGER_COLOR_YELLOW,  CxxUtils::LogLevel::Warning,    __VA_ARGS__)
#define LogFixme(...)   CXX_UTILS_LOGGER_(" fixme ",    CXX_UTILS_LOGGER_COLOR_GREEN,   CxxUtils::LogLevel::Warning,    __VA_ARGS__)
#define LogErrno(...)   CXX_UTILS_LOGGER_(" errno ",    CXX_UTILS_LOGGER_COLOR_YELLOW,  CxxUtils::LogLevel::Error,      strerror(errno))

}


#endif // CXX_UTILS_LOGGER_H
