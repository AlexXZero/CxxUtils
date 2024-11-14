// Since C++20 use std::range::reverse instead

#ifndef CXX_UTILS_REVERSED_H
#define CXX_UTILS_REVERSED_H

#include <iterator> // for std::rbegin(), std::rend()

namespace CxxUtils {

template <typename T>
struct reversion_wrapper { T& iterable; };

template <typename T>
auto begin(reversion_wrapper<T> w) { return std::rbegin(w.iterable); }

template <typename T>
auto end(reversion_wrapper<T> w) { return std::rend(w.iterable); }

template <typename T>
reversion_wrapper<T> reverse(T&& iterable) { return { iterable }; }

}

#endif // CXX_UTILS_REVERSED_H
