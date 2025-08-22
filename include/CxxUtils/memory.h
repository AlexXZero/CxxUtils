/**
 * @brief Provides lightweight wrappers around reference and pointer types.
 *
 * This file provides templated classes Instance, WeakPtr, and Reference,
 * as well as aliases for std::shared_ptr and std::unique_ptr.
 * The `Instance` class wraps a single instance of a type, providing convenient
 * access through pointer and reference operators.
 * The `Reference` class provides a lightweight wrapper around references to
 * objects, allowing access through pointer and reference operators as well.
 * The `WeakPtr` class is a custom implementation of a weak pointer, akin to
 * std::weak_ptr, but with added support for pointer-like access. It allows
 * accessing the underlying object through pointer and reference operators,
 * similar to std::shared_ptr, but with the benefits of weak pointer semantics.
 *
 * Additionally, aliases for `std::shared_ptr` and `std::unique_ptr` are provided
 * for ease of use and compatibility with existing codebases.
 */
#ifndef CXX_UTILS_MEMORY_H
#define CXX_UTILS_MEMORY_H

#include <memory>
#include <cassert>
#include <type_traits>

namespace CxxUtils {

/**
 * @brief Alias for std::shared_ptr.
 * @tparam T Type of the pointed object.
 */
template<typename T>
using SharedPtr = std::shared_ptr<T>;

/**
 * @brief Alias for std::unique_ptr.
 * @tparam T Type of the pointed object.
 * @tparam Deleter Type of the object deleter.
 */
template<typename T, typename Deleter = std::default_delete<T>>
using UniquePtr = std::unique_ptr<T, Deleter>;

/**
 * @brief This class is a custom implementation of a weak pointer.
 *
 * It can be used as a replacement for std::weak_ptr with the added benefit of supporting
 * the -> and * operators, allowing it to be used like a normal pointer.
 * It also implements a `get()` method which returns the raw pointer associated with
 * the stored object.
 *
 * @note User is responsible for ensuring that the pointer is not expired
 *       when these operators are used.
 * @tparam T The type of the object managed by the weak pointer.
 */
template<typename T> class WeakPtr {
public:
    constexpr WeakPtr() noexcept = default;
    template<typename U> WeakPtr(const WeakPtr<U>& r) noexcept : m_wp(r.m_wp) {}
    template<typename U> WeakPtr(const std::weak_ptr<U>& r) noexcept : m_wp(r) {}
    template<typename U> WeakPtr(const SharedPtr<U>& r) noexcept : m_wp(r) {}
    template<typename U> WeakPtr(WeakPtr<U>&& r) noexcept : m_wp(std::move(r.m_wp)) {}
    template<typename U> WeakPtr(std::weak_ptr<U>&& r) noexcept : m_wp(std::forward(r)) {}
    template<typename U> WeakPtr(SharedPtr<U>&& r) noexcept : m_wp(std::forward(r)) {}
    ~WeakPtr() = default;

    template<typename U> WeakPtr<T>& operator=(const WeakPtr<U>& r) noexcept { m_wp = r.m_wp; return *this; }
    template<typename U> WeakPtr<T>& operator=(const std::weak_ptr<U>& r) noexcept { m_wp = r; return *this; }
    template<typename U> WeakPtr<T>& operator=(const SharedPtr<U>& r) noexcept { m_wp = r; return *this; }
    template<typename U> WeakPtr<T>& operator=(WeakPtr<U>&& r) noexcept { m_wp = std::move(r.m_wp); return *this; }
    template<typename U> WeakPtr<T>& operator=(std::weak_ptr<U>&& r) noexcept { m_wp.operator=(std::forward(r)); return *this; }
    template<typename U> WeakPtr<T>& operator=(SharedPtr<U>&& r) noexcept { m_wp.operator=(std::forward(r)); return *this; }

    /**
     * @brief Provides access to the owned object of type `T`.
     *
     * This operator returns a raw pointer to the owned object of type `T`
     * that is being pointed to by the current `WeakPtr` object.
     *
     * @return A pointer to the owned object of type `T`.
     * @throws std::bad_weak_ptr if the associated object has already been destroyed.
     */
    T* operator->() const {
        auto sp = m_wp.lock();
        if (!sp) throw std::bad_weak_ptr();
        return sp.get();
    }

    /**
     * @brief Dereferences the owned object of type `T`.
     *
     * This operator returns a reference to the owned object of type `T`
     * that is being pointed to by the current `WeakPtr` object.
     *
     * @return A reference to the owned object of type `T`.
     * @throws std::bad_weak_ptr if the associated object has already been destroyed.
     */
    T& operator*() const {
        auto sp = m_wp.lock();
        if (!sp) throw std::bad_weak_ptr();
        return *sp;
    }

    /**
     * @brief Conversion operator that returns whether the associated object has expired.
     *
     * This method provides a convenient way to check if the `WeakPtr` is still valid.
     * It returns `true` if the associated object has not expired, and `false` otherwise.
     *
     * @return `true` if the associated object has not expired, `false` otherwise.
     */
    explicit operator bool() const noexcept { return expired(); }

    /**
     * Returns a pointer to the shared object managed by the associated WeakPtr
     * if it is still valid, otherwise returns a null pointer.
     *
     * @return Pointer to the managed object if it is still valid, or a null pointer.
     */
    T* get() const {
        auto sp = m_wp.lock();
        if (!sp) throw std::bad_weak_ptr();
        return sp.get();
    }

    void reset() noexcept { m_wp.reset(); }
    void swap(WeakPtr<T>& r) noexcept { m_wp.swap(r.m_wp); }
    void swap(std::weak_ptr<T>& r) noexcept { m_wp.swap(r); }

    long use_count() const noexcept { return m_wp.use_count(); }
    bool expired() const noexcept { return m_wp.expired(); }
    SharedPtr<T> lock() const noexcept { return m_wp.lock(); }
    template<typename U> bool owner_before(const WeakPtr<U>& other) const noexcept { return m_wp.owner_before(other.m_wp); }
    template<typename U> bool owner_before(const std::weak_ptr<U>& other) const noexcept { return m_wp.owner_before(other); }
    template<typename U> bool owner_before(const SharedPtr<U>& other) const noexcept { return m_wp.owner_before(other); }

private:
    std::weak_ptr<T> m_wp;
};

/**
 * @brief Wrapper class to ensure that a pointer is never null.
 *
 * This utility enforces non-null pointer semantics at runtime (via assert)
 * and compile-time (disallowing nullptr construction/assignment).
 *
 * Inspired by the GSL's `not_null` utility.
 *
 * @tparam Pointer A pointer-like type (e.g., raw pointer, std::shared_ptr, std::unique_ptr).
 */
template<typename Pointer>
class NotNull {
public:
    //static_assert(is_comparable_with_nullptr<Pointer>::value, "Pointer should be comparable with nullptr.");

    /**
     * @brief Constructs a NotNull from a convertible pointer-like object.
     *
     * Asserts at runtime that the pointer is not null.
     *
     * @tparam T Type of the incoming pointer-like object.
     * @param value A pointer-like object that must not be null.
     *
     * @note Construction from nullptr or NotNull itself is disallowed.
     */
    template <typename T, typename = std::enable_if_t<
                std::is_convertible<T, Pointer>::value
             && !std::is_same<std::decay_t<T>, NotNull>::value
             && !std::is_same<std::decay_t<T>, std::nullptr_t>::value>>
    constexpr NotNull(T&& value) noexcept(std::is_nothrow_constructible<Pointer, T&&>::value)
        : m_pointer(std::forward<T>(value)) { assert(m_pointer != nullptr); }

    /**
     * @brief Copy constructor from another NotNull of convertible type.
     *
     * @tparam T Underlying pointer type of the other NotNull.
     * @param other Another NotNull object.
     */
    template <typename T, typename = std::enable_if_t<std::is_convertible<T, Pointer>::value>>
    constexpr NotNull(const NotNull<T>& other) noexcept(noexcept(NotNull(other.underlying())))
        : NotNull(other.underlying()) {}

    /**
     * @brief Default copy/move constructors and copy/move assignment operators.
     */
    NotNull(const NotNull& other) noexcept(std::is_nothrow_copy_constructible_v<Pointer>) = default;
    NotNull& operator=(const NotNull& other) noexcept(std::is_nothrow_copy_assignable_v<Pointer>) = default;
    NotNull(NotNull&& other) noexcept(std::is_nothrow_move_constructible_v<Pointer>) = default;
    NotNull& operator=(NotNull&& other) noexcept(std::is_nothrow_move_assignable_v<Pointer>) = default;

    /**
     * @brief Accesses the underlying pointer.
     *
     * Useful when you need to access smart pointer features, e.g. use_count(), etc.
     *
     * @return A const reference to the internal pointer-like object.
     */
    [[nodiscard]] constexpr const Pointer& underlying() const noexcept { return m_pointer; }

    /**
     * @brief Returns raw pointer to the object managed by the pointer-like type.
     *
     * @return Raw pointer (e.g., T*) to the pointed-to object.
     */
    [[nodiscard]] constexpr auto get() const noexcept/*(std::is_pointer_v<Pointer> || noexcept(std::declval<const Pointer&>().get()))*/ {
        if constexpr (std::is_pointer_v<Pointer>) {
            return m_pointer;
        } else {
            return m_pointer.get();
        }
    }

    /**
     * @brief Implicit conversion to the underlying pointer.
     */
    constexpr operator Pointer() const noexcept { return underlying(); }

    /**
     * @brief Dereference operators.
     *
     * @return Reference to the pointed-to object.
     */
    constexpr decltype(auto) operator->() const noexcept(noexcept(get())) { return get(); }
    constexpr decltype(auto) operator*() const noexcept(noexcept(*get())) { return *get(); }

    /**
     * @brief Deleted equality comparison with nullptr.
     *
     * Prevents redundant checks like `if (notNullPtr == nullptr)`.
     */
    bool operator==(std::nullptr_t) const = delete;
    bool operator!=(std::nullptr_t) const = delete;
    operator bool() const = delete;

    /**
     * @brief Swaps the underlying pointer with another.
     *
     * @param other The other pointer to swap with.
     */
    template <class T>
    constexpr void swap(T& other) noexcept(noexcept(std::swap(std::declval<Pointer&>(), std::declval<T&>()))) { std::swap(m_pointer, other); }
    friend void swap(NotNull& a, NotNull& b) noexcept(noexcept(a.swap(b))) { a.swap(b); }

    /**
     * @brief Deleted constructor and assignment from nullptr.
     *
     * Disallows assignment with a null pointer constant.
     */
    NotNull(std::nullptr_t) = delete;
    NotNull& operator=(std::nullptr_t) = delete;

private:
    Pointer m_pointer; ///< The wrapped, non-null pointer.
};

/**
 * @brief Equality comparison operators for NotNull objects.
 *
 * These operators provide symmetric comparison between NotNull objects and other types,
 * as well as between two NotNull objects. All comparisons delegate to the underlying
 * pointer comparison operators.
 *
 * @tparam T Type of the left-hand side operand
 * @tparam U Type of the right-hand side operand
 * @param lhs Left-hand side operand (any comparable type or NotNull)
 * @param rhs Right-hand side NotNull object or comparable type
 * @return bool Result of the comparison between the underlying values
 * @note These operators handle all combinations: T == NotNull<U>, NotNull<T> == U,
 *       and NotNull<T> == NotNull<U>. The same applies to != operator.
 * @note Comparison with nullptr is explicitly deleted to prevent accidental null checks.
 */
template <class T, class U>
constexpr auto operator==(const T& lhs, const NotNull<U>& rhs) noexcept(noexcept(lhs == rhs.underlying()))
    -> decltype(lhs == rhs.underlying()) { return lhs == rhs.underlying(); }
template <class T, class U>
constexpr auto operator!=(const T& lhs, const NotNull<U>& rhs) noexcept(noexcept(lhs != rhs.underlying()))
    -> decltype(lhs != rhs.underlying()) { return lhs != rhs.underlying(); }
template <class T, class U>
constexpr auto operator==(const NotNull<T>& lhs, const U& rhs) noexcept(noexcept(lhs.underlying() == rhs))
    -> decltype(lhs.underlying() == rhs) { return lhs.underlying() == rhs; }
template <class T, class U>
constexpr auto operator!=(const NotNull<T>& lhs, const U& rhs) noexcept(noexcept(lhs.underlying() != rhs))
    -> decltype(lhs.underlying() != rhs) { return lhs.underlying() != rhs; }
template <class T, class U>
constexpr auto operator==(const NotNull<T>& lhs, const NotNull<U>& rhs) noexcept(noexcept(lhs.underlying() == rhs.underlying()))
    -> decltype(lhs.underlying() == rhs.underlying()) { return lhs.underlying() == rhs.underlying(); }
template <class T, class U>
constexpr auto operator!=(const NotNull<T>& lhs, const NotNull<U>& rhs) noexcept(noexcept(lhs.underlying() != rhs.underlying()))
    -> decltype(lhs.underlying() != rhs.underlying()) { return lhs.underlying() != rhs.underlying(); }

enum class StoragePolicy {
    HeapLess,
    StoreInHeap,
    Shared,
};

/**
 * @brief A lightweight wrapper around a single instance of type T.
 * Provides access to the underlying instance through pointer and reference operators.
 * @tparam T The type of the instance.
 */
template<typename T, StoragePolicy policy = (!std::is_abstract_v<T> && sizeof(T) <= 256) ? StoragePolicy::HeapLess : StoragePolicy::StoreInHeap>
class Instance;

template<typename T>
using HeapInstance = Instance<T, StoragePolicy::StoreInHeap>;

template<typename T>
using SharedInstance = Instance<T, StoragePolicy::Shared>;

// Specialization for HeapLessInstance
template<typename T>
class Instance<T, StoragePolicy::HeapLess> {
public:
    static_assert(!std::is_abstract<T>::value, "T must not be abstract");

    /**
     * @brief Constructs an Instance object with the given arguments forwarded to the constructor of T.
     * @tparam Args Parameter pack for the constructor arguments.
     * @param args The arguments to be forwarded to the constructor of T.
     */
    template<typename... Args>
    constexpr Instance(Args&&... args) noexcept(std::is_nothrow_constructible_v<T>) : m_instance(std::forward<Args>(args)...) {}
    ~Instance() = default;
    constexpr Instance(const Instance& other) noexcept(std::is_nothrow_copy_constructible_v<T>) : m_instance(other.m_instance) {}
    constexpr Instance(Instance&& other) noexcept(std::is_nothrow_move_constructible_v<T>) : m_instance(std::move(other.m_instance)) {}

    /**
     * @brief Move assignment operator for Instance objects.
     * @param other Another Instance object to move from.
     * @return Reference to the modified Instance object.
     */
    constexpr Instance& operator=(Instance&& other) noexcept(std::is_nothrow_move_assignable_v<T>) {
        m_instance = std::move(other.m_instance);
        return *this;
    }

    /**
     * @brief Copy assignment operator for Instance objects.
     * @param other Another Instance object to copy from.
     * @return Reference to the modified Instance object.
     */
    constexpr Instance& operator=(const Instance& other) noexcept(std::is_nothrow_copy_assignable_v<T>) {
        m_instance = other.m_instance;
        return *this;
    }

    /**
     * @brief Accesses the underlying instance through a pointer.
     * @return Pointer to the underlying instance.
     */
    constexpr const T* operator->() const noexcept {
        return &m_instance;
    }
    constexpr T* operator->() noexcept {
        return &m_instance;
    }

    /**
     * @brief Dereferences the underlying instance.
     * @return Reference to the underlying instance.
     */
    constexpr const T& operator*() const noexcept {
        return m_instance;
    }
    constexpr T& operator*() noexcept {
        return m_instance;
    }

    /**
     * @brief Conversion operator that returns the associated object.
     * @return Reference to the underlying instance.
     */
    constexpr operator const T&() const noexcept {
        return m_instance;
    }
    constexpr operator T&() noexcept {
        return m_instance;
    }

private:
    T m_instance;
};

// Specialization for HeapInstance
template<typename T>
class Instance<T, StoragePolicy::StoreInHeap> {
public:
    /**
     * @brief Constructs an Instance object with the given arguments forwarded to the constructor of T (or Heir for abstract classes).
     * @tparam Args Parameter pack for the constructor arguments.
     * @param args The arguments to be forwarded to the constructor of T or Heir.
     */
    template<typename... Args>
    constexpr Instance(Args&&... args) : m_instance(std::make_unique<T>(std::forward<Args>(args)...)) {}
    template<typename Heir, typename... Args>
    constexpr Instance(Args&&... args) : m_instance(std::make_unique<Heir>(std::forward<Args>(args)...)) {}
    ~Instance() = default;
    constexpr Instance(const Instance& other) : m_instance(std::make_unique<T>(*other)) {}
    constexpr Instance(Instance&& other) noexcept : m_instance(std::move(other.m_instance)) {}

    /**
     * @brief Move assignment operator for Instance objects.
     * @param other Another Instance object to move from.
     * @return Reference to the modified Instance object.
     */
    constexpr Instance& operator=(Instance&& other) noexcept {
        m_instance = std::move(other.m_instance);
        return *this;
    }

    /**
     * @brief Copy assignment operator for Instance objects.
     * @param other Another Instance object to copy from.
     * @return Reference to the modified Instance object.
     */
    constexpr Instance& operator=(const Instance& other) noexcept(std::is_nothrow_copy_assignable_v<T>) {
        assert(m_instance != nullptr);
        assert(other.m_instance != nullptr);
        *m_instance = *other.m_instance;
        return *this;
    }

    /**
     * @brief Accesses the underlying instance through a pointer.
     * @return Pointer to the underlying instance.
     */
    constexpr const T* operator->() const noexcept {
        assert(m_instance != nullptr);
        return m_instance.get();
    }
    constexpr T* operator->() noexcept {
        assert(m_instance != nullptr);
        return m_instance.get();
    }

    /**
     * @brief Dereferences the underlying instance.
     * @return Reference to the underlying instance.
     */
    constexpr const T& operator*() const noexcept {
        assert(m_instance != nullptr);
        return *m_instance;
    }
    constexpr T& operator*() noexcept {
        assert(m_instance != nullptr);
        return *m_instance;
    }

    /**
     * @brief Conversion operator that returns the associated object.
     * @return Reference to the underlying instance.
     */
    constexpr operator const T&() const noexcept {
        assert(m_instance != nullptr);
        return *m_instance;
    }
    constexpr operator T&() noexcept {
        assert(m_instance != nullptr);
        return *m_instance;
    }

private:
    std::unique_ptr<T> m_instance;
};

// Specialization for SharedInstance
template<typename T>
class Instance<T, StoragePolicy::Shared> {
public:
    /**
     * @brief Constructs an Instance object with the given arguments forwarded to the constructor of T (or Heir for abstract classes).
     * @tparam Args Parameter pack for the constructor arguments.
     * @param args The arguments to be forwarded to the constructor of T or Heir.
     */
    template<typename... Args>
    constexpr Instance(Args&&... args) : m_instance(std::make_shared<T>(std::forward<Args>(args)...)) {}
    template<typename Heir, typename... Args>
    constexpr Instance(Args&&... args) : m_instance(std::make_shared<Heir>(std::forward<Args>(args)...)) {}
    constexpr Instance(std::shared_ptr<T> sp) : m_instance(sp) { assert(sp != nullptr); } // Constructor from shared_ptr
    ~Instance() = default;
    constexpr Instance(const Instance& other) noexcept : m_instance(other.m_instance) { assert(m_instance != nullptr); }
    constexpr Instance(Instance&& other) noexcept : m_instance(other.m_instance) { assert(m_instance != nullptr); } // same as copy constructor to avoid incorrect internal state of the moved-from object

    /**
     * @brief Move assignment operator for Instance objects.
     * @param other Another Instance object to move from.
     * @return Reference to the modified Instance object.
     */
    constexpr Instance& operator=(Instance&& other) noexcept {
        assert(m_instance != nullptr);
        m_instance = other.m_instance;
        return *this;
    }

    /**
     * @brief Copy assignment operator for Instance objects.
     * @param other Another Instance object to copy from.
     * @return Reference to the modified Instance object.
     */
    constexpr Instance& operator=(const Instance& other) noexcept {
        assert(m_instance != nullptr);
        m_instance = other.m_instance;
        return *this;
    }

    /**
     * @brief Accesses the underlying instance through a pointer.
     * @return Pointer to the underlying instance.
     */
    constexpr const T* operator->() const noexcept {
        assert(m_instance != nullptr);
        return m_instance.get();
    }
    constexpr T* operator->() noexcept {
        assert(m_instance != nullptr);
        return m_instance.get();
    }

    /**
     * @brief Dereferences the underlying instance.
     * @return Reference to the underlying instance.
     */
    constexpr const T& operator*() const noexcept {
        assert(m_instance != nullptr);
        return *m_instance;
    }
    constexpr T& operator*() noexcept {
        assert(m_instance != nullptr);
        return *m_instance;
    }

    /**
     * @brief Conversion operator that returns the associated object.
     * @return Reference to the underlying instance.
     */
    constexpr operator const T&() const noexcept {
        assert(m_instance != nullptr);
        return *m_instance;
    }
    constexpr operator T&() noexcept {
        assert(m_instance != nullptr);
        return *m_instance;
    }

private:
    std::unique_ptr<T> m_instance;
};

/**
 * @brief A lightweight wrapper around a reference to an object.
 * Provides access to the referenced object through pointer and reference operators.
 * @tparam T The type of the referenced object.
 */
template<typename T> class Reference {
public:
    /**
     * @brief Constructs a Reference object that refers to the given reference or pointed by the given pointer.
     * @param reference The reference to be wrapped.
     * @param instance The instance to be referenced.
     * @param shared_pointer The shared pointer whose pointed object will be referenced.
     * @param unique_pointer The unique pointer whose pointed object will be referenced.
     * @param weak_pointer The weak pointer whose pointed object will be referenced.
     */
    constexpr Reference(T& reference) noexcept : m_reference(&reference) { assert(m_reference != nullptr); }
    constexpr Reference(const Reference<T>& reference) noexcept : m_reference(reference.m_reference) { assert(m_reference != nullptr); }
    constexpr Reference(Instance<T, StoragePolicy::HeapLess>& instance) noexcept : m_reference(&*instance) { assert(m_reference != nullptr); }
    constexpr Reference(Instance<T, StoragePolicy::StoreInHeap>& instance) noexcept : m_reference(&*instance) { assert(m_reference != nullptr); }
    constexpr Reference(const SharedPtr<T>& shared_pointer) noexcept : m_reference(shared_pointer.get()) { assert(m_reference != nullptr); }
    constexpr Reference(const UniquePtr<T>& unique_pointer) noexcept : m_reference(unique_pointer.get()) { assert(m_reference != nullptr); }
    constexpr Reference(const WeakPtr<T>& weak_pointer) noexcept : m_reference(weak_pointer.lock().get()) { assert(m_reference != nullptr); }
    ~Reference() = default;

    /**
     * @brief Copy assignment operator for Reference objects.
     * @param other Another Reference object to copy from.
     * @return Reference to the modified Reference object.
     */
    constexpr Reference& operator=(const Reference& other) noexcept {
        assert(m_reference != nullptr && other.m_reference != nullptr);
        m_reference = other.m_reference;
        return *this;
    }

    constexpr bool operator==(const Reference& other) const noexcept {
        return m_reference == other.m_reference;
    }
    constexpr bool operator!=(const Reference& other) const noexcept {
        return m_reference != other.m_reference;
    }

    /**
     * @brief Accesses the referenced object through a pointer.
     * @return Pointer to the referenced object.
     */
    constexpr const T* operator->() const noexcept {
        assert(m_reference != nullptr);
        return m_reference;
    }
    constexpr T* operator->() noexcept {
        assert(m_reference != nullptr);
        return m_reference;
    }

    /**
     * @brief Dereferences the referenced object.
     * @return Reference to the referenced object.
     */
    constexpr const T& operator*() const noexcept {
        assert(m_reference != nullptr);
        return *m_reference;
    }
    constexpr T& operator*() noexcept {
        assert(m_reference != nullptr);
        return *m_reference;
    }

    /**
     * @brief Conversion operator that returns the associated object.
     * @return Reference to the referenced object.
     */
    constexpr operator const T&() const noexcept {
        assert(m_reference != nullptr);
        return *m_reference;
    }
    constexpr operator T&() noexcept {
        assert(m_reference != nullptr);
        return *m_reference;
    }

private:
    T* m_reference; /**< Pointer to the referenced object. */
};

}

#endif // CXX_UTILS_MEMORY_H
