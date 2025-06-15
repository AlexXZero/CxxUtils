#ifndef CXX_UTILS_OBSERVER_H
#define CXX_UTILS_OBSERVER_H

#include <functional>
#include <memory>

namespace CxxUtils {

/**
 * @brief Type definition for an observer token used to automatically manage observer's lifetimes.
 */
using ObserverToken = std::shared_ptr<void>;

/**
 * @brief A class that manages a collection of observers.
 *
 * This class provides functionality to add, remove, and notify a collection of observer handlers.
 * @tparam Handler The type of the observer handler.
 */
template<typename Handler>
class ObserverList final {
public:
    /**
     * @brief Default constructor and destructor for the ObserverList class.
     */
    ObserverList() = default;
    ~ObserverList() = default;

    /**
     * @brief Add an observer handler.
     *
     * Creates a shared pointer to the provided handler and adds it to the list of handlers.
     * @param handler The handler to be added as an observer.
     * @return An observer token that can be used to remove the handler.
     */
    [[nodiscard]] ObserverToken set(Handler&& handler) {
        auto handler_sp = std::make_shared<Handler>(std::forward<Handler>(handler));
        m_handlers.emplace_back(handler_sp);
        return handler_sp;
    }

    /**
     * @brief Notify all non-expired observer handlers with given arguments.
     *
     * @tparam Args The types of arguments to be passed to the observer handlers.
     * @param args The arguments to be passed to the observer handlers.
     * @note All expired handlers will be removed.
     */
    template<typename... Args>
    void notify(const Args&... args) const {
        static_assert(std::is_invocable_v<Handler, Args...>, "Handler must be callable with provided arguments");

        // Note: const_cast is used here because this method logically behaves as const,
        // but must mutate m_handlers to remove expired observers.
        auto& handlers = const_cast<std::vector<std::weak_ptr<Handler>>&>(m_handlers);

        for (std::size_t i = 0u; i < handlers.size(); ) {
            if (auto handler_sp = handlers[i].lock()) {
                // Note: std::forward is intentionally not used — forwarding r-values would move
                //       them into the first handler, leaving them in an invalid state for
                //       subsequent handlers (undefined behavior).
                (*handler_sp)(args...);
                ++i;
            } else { // Handler has expired, swap it with last one and pop back (no order guarantee)
                handlers[i] = std::move(handlers.back());
                handlers.pop_back();
                // don't increment i, since swapped element at i is new and must be checked
            }
        }
    }

    /**
     * @brief Get the current number of registered observer handlers.
     *
     * Returns the count of active observer handlers currently registered with the ObserverList instance.
     *
     * @return The number of registered observer handlers.
     */
    [[nodiscard]] std::size_t count() const {
        return std::count_if(m_handlers.begin(), m_handlers.end(), [](const std::weak_ptr<Handler>& h) { return !h.expired(); });
    }

    /**
     * @brief Fast check for any registered observer entries.
     *
     * Returns true if any entries are present, including expired ones.
     * Does not remove expired handlers. Use for performance-sensitive checks.
     * Use `count()` if you need accurate, cleaned-up status.
     *
     * @return @c true if any entries exist; @c false otherwise.
     */
    [[nodiscard]] bool hasEntries() const {
        return !m_handlers.empty();
    }

    // Backward compatibility methods
    [[nodiscard, deprecated]] ObserverToken Set(Handler&& handler) { return set(std::forward<Handler>(handler)); }
    template<typename... Args> [[deprecated]] void Invoke(Args&&... args) const { notify(std::forward<Args>(args)...); }
    [[nodiscard, deprecated]] std::size_t Count() const { return count(); }

private:
    std::vector<std::weak_ptr<Handler>> m_handlers; /**< A collection of observer handlers. */
    // TODO: mutable std::mutex m_mutex; // Consider adding mutex for thread safety if needed.
};
template<typename Handler> using Observers [[deprecated]] = ObserverList<Handler>;

}

#endif // CXX_UTILS_OBSERVER_H
