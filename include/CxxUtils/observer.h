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
 * This class provides functionality to add, remove, and notify a collection of observers.
 * @tparam Observer The type of the observer.
 */
template<typename Observer>
class ObserverList final {
public:
    /**
     * @brief Default constructor and destructor for the ObserverList class.
     */
    ObserverList() = default;
    ~ObserverList() = default;

    /**
     * @brief Set an observer using a shared_ptr.
     *
     * Adds the observer to the internal list and returns a token representing the observer.
     * The token can be used later to remove the observer.
     *
     * @param observer A shared pointer to the observer object.
     * @return ObserverToken Token representing the registered observer.
     */
    [[nodiscard]] ObserverToken set(std::shared_ptr<Observer> observer) {
        m_observers.emplace_back(observer);
        return observer;
    }

    /**
     * @brief Set an observer using a raw reference (non-owning).
     *
     * This is typically used for interface-style observers, such as those that rely on
     * `notify<&Observer::method>(args...)`.
     *
     * @param observer Reference to an observer object.
     * @return ObserverToken Token representing the registered observer.
     */
    [[nodiscard]] ObserverToken set(Observer& observer) {
        return set(std::shared_ptr<Observer>(&observer, [](Observer*) {}));
    }

    /**
     * @brief Add an observer handler via a generic callable (e.g., std::function, lambda, functor, etc.).
     *
     * Creates a shared pointer to the provided handler and adds it to the list of handlers.
     * @tparam Handler Type of the handler; must be convertible to Observer.
     * @param handler The handler to be added as an observer.
     * @return An observer token that can be used to remove the handler.
     */
    template<typename Handler, typename = std::enable_if_t<std::is_convertible_v<Handler, Observer>>>
    [[nodiscard]] ObserverToken set(Handler&& handler) {
        return set(std::make_shared<Observer>(std::forward<Handler>(handler)));
    }

    /**
     * @brief Notify all non-expired observer handlers with given arguments.
     *
     * @tparam Args The types of arguments to be passed to the observer handlers.
     * @param args The arguments to be passed to the observer handlers.
     * @note All expired handlers will be removed.
     */
    template<typename... Args, typename = std::enable_if_t<std::is_invocable_v<Observer, Args...>>>
    void notify(const Args&... args) const {
        // Note: const_cast is used here because this method logically behaves as const,
        // but must mutate m_observers to remove expired observers.
        auto& handlers = const_cast<std::vector<std::weak_ptr<Observer>>&>(m_observers);

        for (std::size_t i = 0u; i < handlers.size(); ) {
            if (auto handler_sp = handlers[i].lock()) {
                // Note: std::forward is intentionally not used — forwarding r-values would move
                //       them into the first handler, leaving them in an invalid state for
                //       subsequent handlers (undefined behavior).
                (*handler_sp)(args...);
                ++i;
            } else { // Observer has expired, swap it with last one and pop back (no order guarantee)
                handlers[i] = std::move(handlers.back());
                handlers.pop_back();
                // don't increment i, since swapped element at i is new and must be checked
            }
        }
    }

    /**
     * @brief Notify all non-expired interface-style observers, like `notify<&Observer::method>(args...)`.
     *
     * @tparam Method Pointer to the member function to invoke on each observer.
     * @tparam Args The types of arguments to be passed to the observer handlers.
     * @param args The arguments to be passed to the observer handlers.
     * @note All expired handlers will be removed.
     * @pre Method must be a pointer to a member function.
     */
    template<auto Method, typename... Args>
    void notify(const Args&... args) const {
        static_assert(std::is_member_function_pointer<decltype(Method)>::value, "Method must be a member function pointer");

        //TODO: using ClassType = typename get_class_type<decltype(Method)>::type;
        //static_assert(std::is_base_of<ClassType, Observer>::value, "Method must belong to the interface Observer");

        // Note: const_cast is used here because this method logically behaves as const,
        // but must mutate m_observers to remove expired observers.
        auto& observers = const_cast<std::vector<std::weak_ptr<Observer>>&>(m_observers);

        for (size_t i = 0; i < observers.size();) {
            if (auto sp = observers[i].lock()) {
                // Note: std::forward is intentionally not used — forwarding r-values would move
                //       them into the first handler, leaving them in an invalid state for
                //       subsequent observers (undefined behavior).
                ((*sp).*Method)(args...);
                ++i;
            } else { // Observer has expired, swap it with last one and pop back (no order guarantee)
                observers[i] = std::move(observers.back());
                observers.pop_back();
                // don't increment i, since swapped element at i is new and must be checked
            }
        }
    }

    /**
     * @brief Get the current number of registered observers.
     *
     * Returns the count of active observers currently registered with the ObserverList instance.
     *
     * @return The number of registered observers.
     */
    [[nodiscard]] std::size_t count() const {
        return std::count_if(m_observers.begin(), m_observers.end(), [](const std::weak_ptr<Observer>& h) { return !h.expired(); });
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
        return !m_observers.empty();
    }

    // Backward compatibility methods
    [[nodiscard, deprecated]] ObserverToken Set(Observer&& handler) { return set(std::forward<Observer>(handler)); }
    template<typename... Args> [[deprecated]] void Invoke(Args&&... args) const { notify(std::forward<Args>(args)...); }
    [[nodiscard, deprecated]] std::size_t Count() const { return count(); }

private:
    std::vector<std::weak_ptr<Observer>> m_observers; /**< A collection of observers. */
    // TODO: mutable std::mutex m_mutex; // Consider adding mutex for thread safety if needed.
};
template<typename Observer> using Observers [[deprecated]] = ObserverList<Observer>;

}

#endif // CXX_UTILS_OBSERVER_H
