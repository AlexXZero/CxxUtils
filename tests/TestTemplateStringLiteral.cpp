#include "UTest.hpp"
#include <CxxUtils/template_string.h>

// Test literal operator for creating TemplateStringLiteral
template <typename T, T... Chars>
constexpr CxxUtils::TemplateStringLiteral<Chars...> operator""_cts() noexcept { return {}; }

using Hello  = decltype("Hello"_cts);

static_assert(std::string_view(Hello::value) == "Hello", "Hello test failed");
static_assert(CxxUtils::IsTemplateStringLiteral<Hello>, "Hello type test failed");
static_assert(sizeof(Hello::value) == 6, "Hello size test failed"); // 5 characters + null terminal
