#ifndef CXX_UTILS_DEMANGLE_H
#define CXX_UTILS_DEMANGLE_H

#include <new>
#include <type_traits>
#include <cxxabi.h>
#include <cstdlib>

namespace CxxUtils {

/**
 * @brief A utility class for demangling C++ type names.
 *
 * This class provides a thread-local buffer to store the result of demangling a C++ type name.
 * It uses the `abi::__cxa_demangle` function to convert mangled names to human-readable names. The class
 * ensures proper memory management and handles possible reallocations during the demangling process.
 *
 * @note `abi::__cxa_demangle` requires a region of memory allocated with `std::malloc`. It may reallocate
 * memory using `std::realloc` if the initial buffer is insufficient, in which case the demangled name will
 * be stored in a newly allocated buffer.
 */
class DemangleBuffer {
public:
    /**
     * @brief Demangle a mangled type name.
     *
     * This static method provides a convenient interface for demangling type names without the need to
     * create a `DemangleBuffer` object. The demangling operation is performed using a thread-local buffer.
     *
     * @param mangledName The mangled type name to demangle.
     * @return The demangled type name as a C-string, or nullptr if demangling fails.
     */
    static const char* demangle(const char* mangledName) {
        thread_local DemangleBuffer buffer;
        return buffer.demangle_(mangledName);
    }

private:
    /**
     * @brief Constructor for `DemangleBuffer`.
     *
     * Allocates an initial buffer with a size of 1024 bytes to store the demangled name.
     * Throws a `std::bad_alloc` exception if memory allocation fails.
     */
    DemangleBuffer() : m_size(1024), m_buffer(reinterpret_cast<char*>(std::malloc(m_size))) {
        if (!m_buffer) throw std::bad_alloc();
    }

    /**
     * @brief Destructor for `DemangleBuffer`.
     *
     * Frees the memory allocated for the demangling buffer.
     */
    ~DemangleBuffer() { std::free(m_buffer); }

    /**
     * @brief Perform the demangling operation.
     *
     * Uses `abi::__cxa_demangle` to demangle the provided mangled name into a human-readable string.
     * If the buffer is too small, it may be reallocated and the demangled name's new address is updated
     * accordingly. In case of memory allocation failure, a `std::bad_alloc` exception is thrown.
     *
     * @param mangledName The mangled type name to demangle.
     * @return The demangled type name as a C-string, or nullptr if demangling fails.
     */
    const char* demangle_(const char* mangledName) {
        int status = 0;
        char* demangledName = abi::__cxa_demangle(mangledName, m_buffer, &m_size, &status);
        if (status == 0 && demangledName != nullptr) { // The demangling operation succeeded.
            // Update buffer since it may be reallocated and `demangledName` contains its new address.
            m_buffer = demangledName;
        } else if (status == -1) { // A memory allocation failure occurred.
            throw std::bad_alloc();
        } else {
            // mangled_name is not a valid name under the C++ ABI mangling rules.
            // Do nothing, return demangledName which contains nullptr to inform the caller about the error.
        }
        return demangledName;
    }

private:
    std::size_t m_size; ///< The size of the demangling buffer.
    char* m_buffer; ///< The std::malloc allocated buffer used to store the demangled name.
};

/**
 * @brief Demangle a mangled C++ type name.
 *
 * This function provides a convenient way to demangle a C++ mangled name into a human-readable form.
 * It uses the `DemangleBuffer` class internally to manage memory and handle the demangling process.
 *
 * @param mangled The mangled type name to demangle.
 * @return A C-string containing the demangled name, or `nullptr` if demangling fails.
 *
 * @note The returned string is valid only until the next call to `CxxUtils::demangle` in the same thread.
 *       The caller should not attempt to free or modify the returned string.
 *
 * @throws std::bad_alloc If memory allocation for the buffer fails.
 */
static inline const char* demangle(const char* mangled) {
    return DemangleBuffer::demangle(mangled);
}

}

#endif // CXX_UTILS_DEMANGLE_H
