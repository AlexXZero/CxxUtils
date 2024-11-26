#ifndef CXX_UTILS_STACKTRACE_H
#define CXX_UTILS_STACKTRACE_H

#include <iostream>
#ifndef WIN32
#include <cassert>
#include <execinfo.h> // backtrace, backtrace_symbols
#ifdef CXX_UTILS_USE_BACKTRACE_SYMBOLS
#include <cxxabi.h> // abi::__cxa_demangle
#include <dlfcn.h> // dladdr
#include <cstring> // strchr, strrchr
#endif
#else
// TODO
#endif

namespace CxxUtils {

template <std::size_t cMaxDepth = 32u>
class StackTrace {
public:
#ifdef WIN32
    constexpr StackTrace() noexcept = default;

    friend std::ostream& operator<<(std::ostream& os, const StackTrace& stack) {
        os << "stack trace is not supported on Windows";
        return os;
    }
#else // !WIN32
    constexpr StackTrace() noexcept : m_size{backtrace(m_trace, cMaxDepth)} { assert(m_size > 0); }

    friend std::ostream& operator<<(std::ostream& os, const StackTrace& stack) {
        os <<  std::hex << "\n***Stacktrace:***\n";

        // Adjust each return address in the stack trace to align with the instruction
        // preceding the function's end (or bottom). This is necessary because return
        // addresses in stack traces often point to the instruction immediately after
        // the function call, which can cause issues with symbol resolution or backtrace
        // parsing. Decrementing the address ensures accurate identification of the
        // correct function during analysis or debugging.
        for (int i = 0; i < stack.m_size; i++) {
            const_cast<StackTrace&>(stack).m_trace[i] = reinterpret_cast<void*>(reinterpret_cast<uintptr_t>(stack.m_trace[i]) - 1);
        }

#ifndef CXX_UTILS_USE_BACKTRACE_SYMBOLS
        for (int i = 0; i < stack.m_size; i++) {
            os << "    -> [0x" << stack.m_trace[i] << "]: ???\n";
        }
#elif !defined(CXX_UTILS_USE_LIBDL)
        char** symbols = backtrace_symbols(stack.m_trace, stack.m_size);
        for (int i = 0; i < stack.m_size; i++) {
#ifndef CXX_UTILS_USE_SYMBOLS_DEMANGLING
            os << "    -> [0x" << stack.m_trace[i] << "]: " << symbols[i] << "\n";
#else // custom parsing + demangling backtrace_symbols output
            struct BacktraceSymbol {
                const char* progName = nullptr; ///< Program/library name (null-terminated).
                const char* funcName = nullptr;  ///< Function name (null-terminated, or nullptr if missing).
                const char* funcOffset = nullptr; ///< Function offset (null-terminated, or nullptr if missing).
                const char* retAddress = nullptr; ///< Return address (null-terminated, or nullptr if missing).
            };

            /**
             * @brief Parses a backtrace symbol string into its components.
             *
             * This function extracts the program/library name, function name, function offset,
             * and return address from a backtrace symbol string, typically produced by `backtrace_symbols`.
             * The input string is modified in-place by replacing certain delimiters with null characters (`\0`).
             *
             * @param symbol A modifiable C-string containing the backtrace symbol to parse.
             *               The string must remain valid for the lifetime of the returned tuple.
             *               If parsing fails, the entire string is treated as the program/library name.
             *
             * @return A `BacktraceSymbol` structure containing the parsed components:
             * - `progName` - Program/library name (null-terminated).
             * - `funcName` - Function name (null-terminated, or `nullptr` if missing).
             * - `funcOffset` - Function offset (null-terminated, or `nullptr` if missing).
             * - `retAddress` - Return address (null-terminated, or `nullptr` if missing).
             *
             * @note
             * - The input string is not modified if parsing fails.
             * - The function assumes well-formed input but handles missing function names gracefully.
             * - Example input: "/lib/x86_64-linux-gnu/libc.so.6(__libc_start_main+0xea) [0x7c8457f9ad0a]".
             */
            static const auto parseBacktraceSymbol = [](char* symbol) {
                BacktraceSymbol result {symbol, nullptr, nullptr, nullptr};

                char* lastOpenParen     = symbol ? std::strrchr(symbol, '(') : nullptr;
                char* plusSign          = lastOpenParen ? std::strchr(lastOpenParen + 1, '+') : nullptr;
                char* closeParen        = plusSign ? std::strchr(plusSign + 1, ')') : nullptr;
                char* openSquareBracket = closeParen ? std::strchr(closeParen + 1, '[') : nullptr;
                char* closeSquareBracket = openSquareBracket ? std::strchr(openSquareBracket + 1, ']') : nullptr;

                if (lastOpenParen && closeParen && openSquareBracket && closeSquareBracket) {
                    *lastOpenParen = '\0';  // Replace '(' with '\0' to terminate the program/lib name

                    // Function name
                    if (plusSign != lastOpenParen + 1) {
                        result.funcName = lastOpenParen + 1;
                    }

                    // Function offset
                    if (plusSign) {
                        *plusSign = '\0';  // Replace '+' with '\0' to terminate the function name
                        result.funcOffset = plusSign + 1;
                    }

                    *closeParen = '\0';  // Replace ')' with '\0' to terminate the function offset or name

                    // Return address
                    result.retAddress = openSquareBracket + 1;
                    *closeSquareBracket = '\0';  // Replace ']' with '\0' to terminate the return address
                }

                return result;
            };

            auto backtraceSymbol = parseBacktraceSymbol(symbols[i]);

            os << "    -> [0x" << stack.m_trace[i] << "]: " << backtraceSymbol.progName << "(";
            if (backtraceSymbol.funcName) {
                int status;
                const char *demangled = abi::__cxa_demangle(backtraceSymbol.funcName, nullptr, nullptr, &status);
                if (status == 0) {
                    os << demangled;
                    std::free((void*)demangled);
                } else {
                    os << backtraceSymbol.funcName;
                }
            } else {
                os << "???";
            }
            os << ")\n";
#endif
        }
        std::free(symbols);
#else // CXX_UTILS_USE_LIBDL
        for (int i = 0; i < stack.m_size; i++) {
            #if 0 // man dladdr:
            typedef struct {
                const char *dli_fname;  /* Pathname of shared object that
                                            contains address */
                void       *dli_fbase;  /* Address at which shared object
                                            is loaded */
                const char *dli_sname;  /* Name of nearest symbol with address
                                            lower than addr */
                void       *dli_saddr;  /* Exact address of symbol named
                                            in dli_sname */
            } Dl_info;
            #endif
            Dl_info info;
            int status;
            dladdr(stack.m_trace[i], &info);
            if (!info.dli_saddr) continue;
            const char *demangled = abi::__cxa_demangle(info.dli_sname, 0, 0, &status);
            if (status != 0) demangled = info.dli_sname;
            os << "    -> [0x" << info.dli_saddr << "]: " << demangled << "\n";
            if (status == 0) std::free((void*)demangled);
        }
#endif

        os << std::dec;
        return os;
    }

private:
    void* m_trace[cMaxDepth];
    int m_size;
#endif // WIN32
};

}

#endif // CXX_UTILS_STACKTRACE_H
