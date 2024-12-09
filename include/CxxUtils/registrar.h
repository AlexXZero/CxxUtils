#ifndef CXX_UTILS_REGISTRAR_H
#define CXX_UTILS_REGISTRAR_H

#include <functional>

namespace CxxUtils {

/**
 * @brief A utility class for static registration and optional unregistration of objects.
 *
 * This class provides a mechanism to register objects or perform initialization at static
 * scope and optionally unregister or clean up during destruction. It ensures that the
 * registration function is called when the `Registrar` is constructed and the unregistration
 * function (if provided) is called when the `Registrar` is destroyed.
 */
class Registrar {
public:
    /**
     * @brief Constructs a Registrar and executes the registration function.
     *
     * The constructor accepts a registration function to be called immediately and
     * optionally an unregistration function to be called upon destruction.
     *
     * @param regFunc A callable that performs the registration or initialization logic.
     * @param unregFunc An optional callable that performs the unregistration or cleanup logic.
     */
    Registrar(std::function<void()> regFunc, std::function<void()> unregFunc = nullptr)
            : m_unregisterFunc(std::move(unregFunc)) { regFunc(); }

    /**
     * @brief Destructor that executes the unregistration function if provided.
     *
     * If an unregistration function was specified during construction, it is
     * called when the `Registrar` instance is destroyed.
     */
    ~Registrar() {
        if (m_unregisterFunc) {
            m_unregisterFunc();
        }
    }

private:
    std::function<void()> m_unregisterFunc; ///< The unregistration or cleanup function.
};

}

#endif // CXX_UTILS_REGISTRAR_H
