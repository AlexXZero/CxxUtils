#include "UTest.hpp"
#include <CxxUtils/enum_flags.h>
#include <cstdint>

enum class TestEnum : std::uint32_t {
    Zeroth  = 0,
    First   = 1 << 0,
    Second  = 1 << 1,
    Third   = 1 << 2
};

UTEST(TestEmptyEnumFlags)
{
    // Given:
    CxxUtils::EnumFlags<TestEnum> test;

    // Then:
    UTEST_ASSERT_FALSE(test.contains(TestEnum::Zeroth));
    UTEST_ASSERT_FALSE(test.contains(TestEnum::First));
    UTEST_ASSERT_FALSE(test.contains(TestEnum::Second));
    UTEST_ASSERT_FALSE(test.contains(TestEnum::Third));
}

UTEST(TestSingleEnumInitialisation)
{
    // Given:
    CxxUtils::EnumFlags<TestEnum> test{TestEnum::First};

    // Then:
    UTEST_ASSERT_FALSE(test.contains(TestEnum::Zeroth));
    UTEST_ASSERT_TRUE(test.contains(TestEnum::First));
    UTEST_ASSERT_FALSE(test.contains(TestEnum::Second));
    UTEST_ASSERT_FALSE(test.contains(TestEnum::Third));
}

UTEST(TestEnumInitialisationList)
{
    // Given:
    CxxUtils::EnumFlags<TestEnum> test{TestEnum::First, TestEnum::Second};

    // Then:
    UTEST_ASSERT_FALSE(test.contains(TestEnum::Zeroth));
    UTEST_ASSERT_TRUE(test.contains(TestEnum::First));
    UTEST_ASSERT_TRUE(test.contains(TestEnum::Second));
    UTEST_ASSERT_FALSE(test.contains(TestEnum::Third));
}

UTEST(TestEqualBitsOrOperator)
{
    // Given:
    CxxUtils::EnumFlags<TestEnum> test{TestEnum::First};

    // When:
    test |= TestEnum::Second;

    // Then:
    UTEST_ASSERT_FALSE(test.contains(TestEnum::Zeroth));
    UTEST_ASSERT_TRUE(test.contains(TestEnum::First));
    UTEST_ASSERT_TRUE(test.contains(TestEnum::Second));
    UTEST_ASSERT_FALSE(test.contains(TestEnum::Third));
}

UTEST(TestBitsOrOperator)
{
    // Given:
    CxxUtils::EnumFlags<TestEnum> test{TestEnum::First};

    // When:
    test = test | TestEnum::Second;

    // Then:
    UTEST_ASSERT_FALSE(test.contains(TestEnum::Zeroth));
    UTEST_ASSERT_TRUE(test.contains(TestEnum::First));
    UTEST_ASSERT_TRUE(test.contains(TestEnum::Second));
    UTEST_ASSERT_FALSE(test.contains(TestEnum::Third));
}

UTEST(TestEqualBitsAndOperator)
{
    // Given:
    CxxUtils::EnumFlags<TestEnum> test{TestEnum::First, TestEnum::Second};

    // When:
    test &= TestEnum::First;

    // Then:
    UTEST_ASSERT_FALSE(test.contains(TestEnum::Zeroth));
    UTEST_ASSERT_TRUE(test.contains(TestEnum::First));
    UTEST_ASSERT_FALSE(test.contains(TestEnum::Second));
    UTEST_ASSERT_FALSE(test.contains(TestEnum::Third));
}

UTEST(TestBitsAndOperator)
{
    // Given:
    CxxUtils::EnumFlags<TestEnum> test{TestEnum::First, TestEnum::Second};

    // When:
    test = test & TestEnum::First;

    // Then:
    UTEST_ASSERT_FALSE(test.contains(TestEnum::Zeroth));
    UTEST_ASSERT_TRUE(test.contains(TestEnum::First));
    UTEST_ASSERT_FALSE(test.contains(TestEnum::Second));
    UTEST_ASSERT_FALSE(test.contains(TestEnum::Third));
}

UTEST(TestClear)
{
    // Given:
    CxxUtils::EnumFlags<TestEnum> test{TestEnum::First};

    // When:
    test.clear();

    // Then:
    UTEST_ASSERT_EQUAL(test, TestEnum::Zeroth);
    UTEST_ASSERT_FALSE(test.contains(TestEnum::Zeroth));
    UTEST_ASSERT_FALSE(test.contains(TestEnum::First));
    UTEST_ASSERT_FALSE(test.contains(TestEnum::Second));
    UTEST_ASSERT_FALSE(test.contains(TestEnum::Third));
}

UTEST(TestEquality)
{
    // Given:
    CxxUtils::EnumFlags<TestEnum> test1{TestEnum::First};
    CxxUtils::EnumFlags<TestEnum> test2{TestEnum::First, TestEnum::Second};
    CxxUtils::EnumFlags<TestEnum> test3{TestEnum::First, TestEnum::Third};

    // When:
    test1 |= TestEnum::Third;

    // Then:
    UTEST_ASSERT_NOT_EQUAL(test1, test2);
    UTEST_ASSERT_EQUAL(test1, test3);
}

UTEST(TestIterators)
{
    // Given:
    const CxxUtils::EnumFlags<TestEnum> test{TestEnum::First, TestEnum::Third};

    // When:
    CxxUtils::EnumFlags<TestEnum> iterated{};
    CxxUtils::EnumFlags<TestEnum> not_iterated{TestEnum::Zeroth, TestEnum::First, TestEnum::Second, TestEnum::Third};
    for (auto flag : test) {
        iterated.set(flag);
        not_iterated.clear(flag);
    }

    // Then:
    UTEST_ASSERT_EQUAL(test, iterated);
    UTEST_ASSERT_EQUAL(CxxUtils::EnumFlags<TestEnum>({TestEnum::Zeroth, TestEnum::Second}), not_iterated);
}
