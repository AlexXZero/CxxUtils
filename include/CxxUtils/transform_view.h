// C++20 users can use std::views::transform from <ranges> instead
#ifndef CXX_UTILS_TRANSFORM_VIEW_H
#define CXX_UTILS_TRANSFORM_VIEW_H

#include <iterator>
#include <utility>
#include <functional>

namespace CxxUtils {

/**
 * @brief A non-owning view that lazily applies a transformation to each element of a container.
 *
 * This class holds a reference to a container and a transformation function or callable.
 * When iterated, it applies the transformation on-the-fly to each element from the container.
 *
 * @tparam Container  The type of the underlying container (must be iterable).
 * @tparam Transform  A callable object (lambda, function pointer, functor) to apply to each element.
 *
 * @note The lifetime of the underlying container must outlive the TransformView instance,
 *       since it holds only a reference to the container.
 *
 * @code
 * std::unordered_map<uint64_t, std::shared_ptr<Object>> m_objects;
 *
 * auto view = CxxUtils::TransformView(m_objects, [](const auto& pair) -> const Object& {
 *     return *pair.second;
 * });
 *
 * for (const Object& obj : view) {
 *     // use obj
 * }
 * @endcode
 */
template<typename Container, typename Transform>
class TransformView {
private:
    class Iterator {
    public:
        using underlying_iterator = decltype(std::begin(std::declval<Container&>()));
        using underlying_traits   = std::iterator_traits<underlying_iterator>;

        using iterator_category = std::forward_iterator_tag; // TODO: use `typename underlying_traits::iterator_category;`
        using reference         = decltype(std::invoke(std::declval<Transform>(), *std::declval<underlying_iterator>()));
        using value_type        = std::remove_cv_t<std::remove_reference_t<reference>>;
        using difference_type   = typename underlying_traits::difference_type;
        using pointer           = value_type*;
        using const_reference   = const value_type&;

        Iterator(underlying_iterator it, const Transform& transform)
            : m_transform(transform), m_it(it) {}

        reference operator*() const { return std::invoke(m_transform, *m_it); }
        Iterator& operator++() { ++m_it; return *this; }
        Iterator operator++(int) { auto tmp = *this; ++(*this); return tmp; }

        bool operator==(const Iterator& other) const { return m_it == other.m_it; }
        bool operator!=(const Iterator& other) const { return m_it != other.m_it; }

    private:
        const Transform& m_transform;
        underlying_iterator m_it;
    };

public:
    using iterator = Iterator;
    using size_type = typename Container::size_type;

    TransformView(Container& container, Transform&& transform)
        : m_container(container), m_transform(std::forward<Transform>(transform)) {}

    iterator begin() const { return iterator(std::begin(m_container), m_transform); }
    iterator end()   const { return iterator(std::end(m_container), m_transform); }
    size_type size() const { return m_container.size(); }

private:
    Container& m_container;                 ///< Reference to the original container (non-owning)
    std::decay_t<Transform> m_transform;    ///< Transformation function
};

}

#endif /* CXX_UTILS_TRANSFORM_VIEW_H */
