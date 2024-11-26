#ifndef CXX_UTILS_EXCEPTION_H
#define CXX_UTILS_EXCEPTION_H

#include "format.h"
#include "stacktrace.h"
#include <stdexcept>

namespace CxxUtils {

/**
 * @brief Exception class with detailed location.
 *
 * Captures the file name, line number, and function name where the exception was thrown.
 */
class Exception : public std::runtime_error {
public:
    Exception(const char* file, const char* function, int line, const Format<>& message)
        : std::runtime_error(message.c_str()), m_file(file), m_function(function), m_line(line) {}

#if 0 // unused
    // anonymous exception
    Exception(const Format<>& message) : Exception("???", "?", -1, message) {}
#endif

    Format<> where() const { return Format("%s:%d: %s", m_file, m_line, m_function); }
    const char* function() const { return m_function; }
    const char* file() const { return m_file; }
    int line() const { return m_line; }
    const StackTrace<>& stacktrace() const { return m_stacktrace; }

private:
    const char* m_file;
    const char* m_function;
    int m_line;
    StackTrace<> m_stacktrace;
};

/* from http://stackoverflow.com/questions/2670816/how-can-i-use-the-compile-time-constant-line-in-a-string */
#define CXX_UTILS_STRINGIZE2(x) #x
#define CXX_UTILS_STRINGIZE(x) CXX_UTILS_STRINGIZE2(x)

// Utility macro for formatting exception messages
#define FormatExceptionMessage(...) Format(__FILE__ ":" CXX_UTILS_STRINGIZE(__LINE__) ": Exception: " __VA_ARGS__)

// Utility macro for throwing std::runtime error with nice exception message which contains place where exception occurs
#define Exception(...) Exception(__FILE__, __PRETTY_FUNCTION__, __LINE__, CxxUtils::FormatExceptionMessage(__VA_ARGS__))

}

#endif /* CXX_UTILS_EXCEPTION_H */
