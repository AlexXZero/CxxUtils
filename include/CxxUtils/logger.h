#ifndef CXX_UTILS_LOGGER_H
#define CXX_UTILS_LOGGER_H

#include <chrono>
#include <iostream>
#include <cassert>
#include <cstring>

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
#ifdef DEBUG_LEVEL
constexpr LogLevel cDebugLevel = DEBUG_LEVEL;
#else
constexpr LogLevel cDebugLevel = CxxUtils::LogLevel::Warning;
#endif


template<LogLevel logLevel>
class Logger {
    static_assert(logLevel != LogLevel::Off);
public:
    template<typename... Args>
    Logger(const char* file, const char* function, unsigned line) noexcept {
        assert(file != nullptr);
        assert(function != nullptr);
        assert(line > 0);

        constexpr const char* cPurple   = "\033[35m";
        constexpr const char* cRed      = "\033[31m";
        constexpr const char* cYellow   = "\033[33m";
        constexpr const char* cGreen    = "\033[32m";
        constexpr const char* cBlue     = "\033[34m";
        constexpr const char* cDefault  = "\033[m";

        static constexpr auto logLevelColor = []() {
            switch (logLevel) {
            case LogLevel::Panic:   return cPurple;
            case LogLevel::Error:   return cRed;
            case LogLevel::Warning: return cYellow;
            case LogLevel::Info:    return cGreen;
            case LogLevel::Debug:   return cBlue;
            case LogLevel::Trace:   return cBlue;
            default:                return cDefault;
            }
        };

        static constexpr auto logLevelName = []() {
            switch (logLevel) {
            case LogLevel::Panic:   return "Panic";
            case LogLevel::Error:   return "Error";
            case LogLevel::Warning: return "Warning";
            case LogLevel::Info:    return "Info";
            case LogLevel::Debug:   return "Debug";
            case LogLevel::Trace:   return "Trace";
            default:                return "";
            }
        };

        if constexpr (logLevel <= cDebugLevel) {
            // Print log timestamp
            auto now = std::chrono::system_clock::now();
            auto time = std::chrono::system_clock::to_time_t(now);
            std::strftime(m_buffer, sizeof(m_buffer), "%Y-%m-%d %H:%M:%S ", std::localtime(&time));
            m_currentPos = std::strlen(m_buffer);
            assert(m_currentPos < sizeof(m_buffer));

            // Print log level
            append("[%s%s%s] ", logLevelColor(), logLevelName(), cDefault);

            // Print log placement
            append("%s:%u: %s: ", file, line, function);
        }
    }

    ~Logger() {
        if constexpr (logLevel <= cDebugLevel) {
            // Add new line character at the end
            if (m_currentPos > sizeof(m_buffer) - 2) {
                m_currentPos = sizeof(m_buffer) - 2;
            }
            m_buffer[m_currentPos++] = '\n';
            m_buffer[m_currentPos] = '\0';

            // Single operator<< usage guarantee avoiding issue of mixing line with other threads' output
            std::cerr << m_buffer;
        }
    }

    template <typename T>
    Logger& operator<<(const T& value) {
        if constexpr (logLevel <= cDebugLevel) {
            if constexpr (std::is_integral<T>::value) {
                append("%lld", static_cast<long long>(value));
            } else if constexpr (std::is_floating_point<T>::value) {
                append("%lf", static_cast<double>(value));
            } else if constexpr (std::is_constructible<std::string_view, T>::value) {
                std::string_view string(value);
                append("%.*s", static_cast<int>(string.size()), string.data());
            } else {
                append("%s", std::to_string(value).c_str());
            }
        }
        return *this;
    }

    template<typename... Args>
    Logger& append(Args... format) {
        if constexpr (logLevel <= cDebugLevel && sizeof...(format) > 0) {
            const auto remainingSpace = sizeof(m_buffer) - m_currentPos - 1;
            const auto written = std::snprintf(m_buffer + m_currentPos, remainingSpace, format...);
            if (written >= 0 && static_cast<size_t>(written) < remainingSpace) {
                m_currentPos += written;
            } else { // buffer is full, drop extra
                m_currentPos = sizeof(m_buffer) - 1;
                m_buffer[m_currentPos] = '\0';
            }
        }
        return *this;
    }

private:
    using FastStackBuffer = char[1024];

    FastStackBuffer m_buffer;
    std::size_t     m_currentPos = 0;
};

#define Log(level, ...) Logger<level>{__FILE__, __FUNCTION__, __LINE__}.append(__VA_ARGS__)
#define LogPanic(...)   Log(CxxUtils::LogLevel::Panic, __VA_ARGS__)
#define LogError(...)   Log(CxxUtils::LogLevel::Error, __VA_ARGS__)
#define LogWarning(...) Log(CxxUtils::LogLevel::Warning, __VA_ARGS__)
#define LogInfo(...)    Log(CxxUtils::LogLevel::Info, __VA_ARGS__)
#define LogDebug(...)   Log(CxxUtils::LogLevel::Debug, __VA_ARGS__)
#define LogTrace(...)   Log(CxxUtils::LogLevel::Trace, __VA_ARGS__)

}

#ifndef NDEBUG // for compatibility with old version
#include <cstdlib> // for std::abort();
#define panic(...)  do {CxxUtils::LogPanic(__VA_ARGS__); std::abort(); } while (0)
#define error(...)  if (CxxUtils::cDebugLevel >= CxxUtils::LogLevel::Error) CxxUtils::LogError(__VA_ARGS__)
#define warning(...)if (CxxUtils::cDebugLevel >= CxxUtils::LogLevel::Warning) CxxUtils::LogWarning(__VA_ARGS__)
#define info(...)   if (CxxUtils::cDebugLevel >= CxxUtils::LogLevel::Info) CxxUtils::LogInfo(__VA_ARGS__)
#define debug(...)  if (CxxUtils::cDebugLevel >= CxxUtils::LogLevel::Debug) CxxUtils::LogDebug(__VA_ARGS__)
#define trace(...)  if (CxxUtils::cDebugLevel >= CxxUtils::LogLevel::Trace) CxxUtils::LogTrace(__VA_ARGS__)

//#define log(...)    std::cerr << "LOG: " << CxxUtils::formatToString_(__VA_ARGS__) << std::endl
#define fixme(...)  std::cerr << "FIXME: " << CxxUtils::formatToString_(__VA_ARGS__) << std::endl
#define print_errno(...) std::cerr << "ERRNO: " << strerror(errno) << std::endl
#else
#define panic(...)   ((void)0)
#define error(...)   ((void)0)
#define warning(...) ((void)0)
#define info(...)    ((void)0)
#define debug(...)   ((void)0)
#define trace()      ((void)0)

//#define log(...)     ((void)0)
#define fixme(...)   ((void)0)
#define print_errno(...) ((void)0)
#endif

#endif // CXX_UTILS_LOGGER_H
