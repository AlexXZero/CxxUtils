#include "UTest.hpp"
#include <CxxUtils/function_traits.h>

template<typename F1, typename F2> bool IsPrototypeMatch(F1&& f1, F2&& f2)
{
    // use full version
    constexpr bool returnTypeMatch = std::is_same_v<typename CxxUtils::function_traits<F1>::return_type, typename CxxUtils::function_traits<F2>::return_type>;
    constexpr bool argumentsCountMatch = CxxUtils::function_traits<F1>::arity == CxxUtils::function_traits<F2>::arity;
#if 1
    bool firstArgumentsTypeMatch = true;
    bool secondArgumentsTypeMatch = true;
    if constexpr (CxxUtils::function_traits<F1>::arity > 0) {
        firstArgumentsTypeMatch = std::is_same_v<typename CxxUtils::function_traits<F1>::arg<0>::type, typename CxxUtils::function_traits<F2>::arg<0>::type>;
    }
    if constexpr (CxxUtils::function_traits<F1>::arity > 1) {
        secondArgumentsTypeMatch = std::is_same_v<typename CxxUtils::function_traits<F1>::arg<1>::type, typename CxxUtils::function_traits<F2>::arg<1>::type>;
    }
#else // Doesn't work as ?: operator is not constexpr
    constexpr bool firstArgumentsTypeMatch = CxxUtils::function_traits<F1>::arity > 0 ?
        std::is_same_v<typename CxxUtils::function_traits<F1>::arg<0>::type, typename CxxUtils::function_traits<F2>::arg<0>::type> : true;
    constexpr bool secondArgumentsTypeMatch = CxxUtils::function_traits<F1>::arity > 1 ?
        std::is_same_v<typename CxxUtils::function_traits<F1>::arg<1>::type, typename CxxUtils::function_traits<F2>::arg<1>::type> : true;
#endif

    // use short version
    constexpr bool returnTypeMatchAlt = std::is_same_v<CxxUtils::return_t<F1>, CxxUtils::return_t<F2>>;
    constexpr bool argumentsCountMatchAlt = CxxUtils::arguments_count<F1> == CxxUtils::arguments_count<F2>;
#if 1
    bool firstArgumentsTypeMatchAlt = true;
    bool secondArgumentsTypeMatchAlt = true;
    if constexpr (CxxUtils::arguments_count<F1> > 0) {
        firstArgumentsTypeMatchAlt = std::is_same_v<CxxUtils::first_argument_t<F1>, CxxUtils::first_argument_t<F2>>;
    }
    if constexpr (CxxUtils::arguments_count<F1> > 1) {
        secondArgumentsTypeMatchAlt = std::is_same_v<CxxUtils::function_argument_t<F1, 1>, CxxUtils::function_argument_t<F2, 1>>;
    }
#else // Doesn't work as ?: operator is not constexpr
    constexpr bool firstArgumentsTypeMatchAlt = CxxUtils::arguments_count<F1> > 0 ?
        std::is_same_v<CxxUtils::first_argument_t<F1>, CxxUtils::first_argument_t<F2>> : true;
    constexpr bool secondArgumentsTypeMatchAlt = CxxUtils::arguments_count<F1> > 1 ?
        std::is_same_v<CxxUtils::function_argument_t<F1, 1>, CxxUtils::function_argument_t<F2, 1>> : true;
#endif

    static_assert(returnTypeMatch == returnTypeMatchAlt);
    static_assert(argumentsCountMatch == argumentsCountMatchAlt);
#if 0
    static_assert(firstArgumentsTypeMatch == firstArgumentsTypeMatchAlt);
    static_assert(secondArgumentsTypeMatch == secondArgumentsTypeMatchAlt);
#endif
    return returnTypeMatch && argumentsCountMatch && firstArgumentsTypeMatch && secondArgumentsTypeMatch;
}

UTEST(TestAlwaysFalse)
{
    static_assert(CxxUtils::always_false_v<std::size_t> == false);
    UTEST_ASSERT_FALSE(CxxUtils::always_false_v<std::size_t>);
}

UTEST(TestFunctionArgumentsMatch)
{
    // Given:
    int IntFunctionWithoutArguments();
    void VoidFunctionWithoutArguments();
    int IntFunctionWithIntArgument(int);
    void VoidFunctionWithIntArgument(int);
    int IntFunctionWithDoubleArgument(double);
    void VoidFunctionWithDoubleArgument(double);
    int IntFunctionWithTwoArguments(double, int);
    void VoidFunctionWithTwoArguments(int, double);
    constexpr auto lambda = [](double, int) { return 0; };

    // Then:
    UTEST_ASSERT_TRUE(IsPrototypeMatch(IntFunctionWithoutArguments, IntFunctionWithoutArguments));
    UTEST_ASSERT_TRUE(IsPrototypeMatch(VoidFunctionWithoutArguments, VoidFunctionWithoutArguments));
    UTEST_ASSERT_TRUE(IsPrototypeMatch(IntFunctionWithIntArgument, IntFunctionWithIntArgument));
    UTEST_ASSERT_TRUE(IsPrototypeMatch(VoidFunctionWithIntArgument, VoidFunctionWithIntArgument));
    UTEST_ASSERT_TRUE(IsPrototypeMatch(IntFunctionWithDoubleArgument, IntFunctionWithDoubleArgument));
    UTEST_ASSERT_TRUE(IsPrototypeMatch(VoidFunctionWithDoubleArgument, VoidFunctionWithDoubleArgument));
    UTEST_ASSERT_TRUE(IsPrototypeMatch(IntFunctionWithTwoArguments, IntFunctionWithTwoArguments));
    UTEST_ASSERT_TRUE(IsPrototypeMatch(VoidFunctionWithTwoArguments, VoidFunctionWithTwoArguments));
    UTEST_ASSERT_TRUE(IsPrototypeMatch(IntFunctionWithTwoArguments, lambda));

    UTEST_ASSERT_FALSE(IsPrototypeMatch(IntFunctionWithoutArguments, VoidFunctionWithoutArguments));
    UTEST_ASSERT_FALSE(IsPrototypeMatch(IntFunctionWithoutArguments, IntFunctionWithIntArgument));
    UTEST_ASSERT_FALSE(IsPrototypeMatch(IntFunctionWithIntArgument, IntFunctionWithDoubleArgument));
    UTEST_ASSERT_FALSE(IsPrototypeMatch(VoidFunctionWithIntArgument, VoidFunctionWithTwoArguments));
    UTEST_ASSERT_FALSE(IsPrototypeMatch(IntFunctionWithDoubleArgument, IntFunctionWithTwoArguments));
}

UTEST(TestClassType)
{
    // Given:
    struct A { void Method(); };
    struct B { void Method(); };

    // Then:
    static_assert(std::is_same_v<CxxUtils::class_type<&A::Method>, A>);
    static_assert(std::is_same_v<CxxUtils::member_function_traits<decltype(&B::Method)>::class_type, B>);
    static_assert(!std::is_same_v<CxxUtils::member_function_traits<decltype(&A::Method)>::class_type, B>);
}
