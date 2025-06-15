#ifndef CXX_UTILS_FUNCTION_TRAITS_H
#define CXX_UTILS_FUNCTION_TRAITS_H

#include <tuple>
#include <type_traits>

namespace CxxUtils {

//=== function traits ===/

#define CXX_UTILS_FUNCTION_TRAITS_FIELDS                                \
    static inline constexpr std::size_t arity = sizeof...(Args);        \
    using return_type = ReturnType;                                     \
    using args_tuple = std::tuple<Args...>;                             \
                                                                        \
    template<std::size_t N, typename = std::enable_if_t<(N < arity)>>   \
    using arg = std::tuple_element<N, args_tuple>;                      \
                                                                        \
    /*template<std::size_t N, typename = std::enable_if_t<(N < arity)>> \
    using arg_t = typename arg<N>::type;*/                              \


// Helper function to deduce the argument types of a callable object
template<typename Func>
struct function_traits : function_traits<decltype(&std::remove_reference_t<Func>::operator())> {};

// Specialization for class member function (including lambda functions)
template<typename ClassType, typename ReturnType, typename... Args>
struct function_traits<ReturnType(ClassType::*)(Args...) const> { CXX_UTILS_FUNCTION_TRAITS_FIELDS; };

// Specialization for regular function types
template<typename ReturnType, typename... Args>
struct function_traits<ReturnType(Args...)> { CXX_UTILS_FUNCTION_TRAITS_FIELDS; };

// Specialization for function pointers
template<typename ReturnType, typename... Args>
struct function_traits<ReturnType(*)(Args...)> { CXX_UTILS_FUNCTION_TRAITS_FIELDS; };

// Specialization for function references
template<typename ReturnType, typename... Args>
struct function_traits<ReturnType(&)(Args...)> { CXX_UTILS_FUNCTION_TRAITS_FIELDS; };

template<typename Func>
inline constexpr std::size_t arguments_count = function_traits<Func>::arity;

template<typename Func, std::size_t N, typename = std::enable_if_t<(N < arguments_count<Func>)>>
using function_argument_t = typename function_traits<Func>::arg<N>::type;

template<typename Func, typename = std::enable_if_t<(arguments_count<Func> > 0)>>
using first_argument_t = function_argument_t<Func, 0>;

template<typename Func>
using return_t = typename function_traits<Func>::return_type;

//=== class type traits ===/

template<typename T>
struct member_function_traits;

// non-const, non-noexcept
template<typename Ret, typename Class, typename... Args>
struct member_function_traits<Ret (Class::*)(Args...)> {
    using class_type = Class;
};

// const-qualified
template<typename Ret, typename Class, typename... Args>
struct member_function_traits<Ret (Class::*)(Args...) const> {
    using class_type = Class;
};

// noexcept-qualified
template<typename Ret, typename Class, typename... Args>
struct member_function_traits<Ret (Class::*)(Args...) noexcept> {
    using class_type = Class;
};

// const + noexcept
template<typename Ret, typename Class, typename... Args>
struct member_function_traits<Ret (Class::*)(Args...) const noexcept> {
    using class_type = Class;
};

template<auto Method>
using class_type = typename member_function_traits<decltype(Method)>::class_type;

//=== always false traits ===/

// See https://stackoverflow.com/questions/57787666/is-it-possible-to-implement-always-false-in-the-c-standard-library
template<typename...>
inline constexpr bool always_false_v = false;

//=== tuple traits ===/

#if 0 // unused
// Extracts the first type from the tuple
template <typename T>
struct tuple_without_first;

template <typename First, typename... Rest>
struct tuple_without_first<std::tuple<First, Rest...>> { using type = std::tuple<Rest...>; };

// Specialization for tuples with only one element (or empty tuples)
template <>
struct tuple_without_first<std::tuple<>> { using type = std::tuple<>; };

// Helper alias template for easier usage
template <typename T>
using tuple_without_first_t = typename tuple_without_first<T>::type;
#endif

#if 0 // unused
// Function to remove the first element from a tuple
template <typename Tuple, std::size_t... Is>
auto tuple_pop_front_impl(const Tuple& t, std::index_sequence<Is...>) {
    return std::make_tuple(std::get<Is + 1>(t)...);
}

template <typename... Args>
auto tuple_pop_front(const std::tuple<Args...>& t) {
    return tuple_pop_front_impl(t, std::make_index_sequence<sizeof...(Args) - 1>{});
}
#endif

}

#endif // CXX_UTILS_FUNCTION_TRAITS_H
