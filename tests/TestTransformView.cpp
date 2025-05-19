#include "UTest.hpp"
#include <CxxUtils/transform_view.h>
#include <CxxUtils/logger.h>
#include <list>

// Ensure that the view works with a const container.
UTEST(TransformConstVector)
{
    // Given:
    const std::vector<int> data {1, 2, 3, 4};
    const std::vector<int> expected {1, 4, 9, 16};

    // When:
    auto view = CxxUtils::TransformView(data, [](int x) { return x * x; });
    std::vector<int> actual(view.begin(), view.end());

    // Then:
    UTEST_ASSERT_EQUAL(expected, actual);
}

// Check that an empty container doesn't break the view.
UTEST(TransformEmptyContainer)
{
    // Given:
    const std::vector<int> emptyVec;

    // When:
    auto view = CxxUtils::TransformView(emptyVec, [](int x) { return x + 1; });

    // Then:
    UTEST_ASSERT_TRUE(view.begin() == view.end());
}

// Test that lambdas with captured state work.
UTEST(TransformWithStatefulLambda)
{
    // Given:
    const std::vector<int> data {1, 2, 3};
    const std::vector<int> expected {5, 10, 15};
    int multiplier = 5;

    // When:
    auto view = CxxUtils::TransformView(data, [multiplier](int x) {
        return x * multiplier;
    });
    std::vector<int> actual(view.begin(), view.end());

    // Then:
    UTEST_ASSERT_EQUAL(expected, actual);
}

// Ensure mutation works correctly through the view.
UTEST(WritableTransformCheck)
{
    // Given:
    std::vector<int> data {1, 2, 3};
    const std::vector<int> expected {11, 12, 13};

    // When:
    auto view = CxxUtils::TransformView(data, [](int& x) -> int& { return x; });
    for (auto& val : view) {
        val += 10;
    }

    // Then:
    UTEST_ASSERT_EQUAL(expected, data);
}

// Verify begin/end range works properly and is usable in STL-style iteration.
UTEST(TransformIteratorProperties)
{
    // Given:
    const std::vector<int> data {10, 20, 30};
    auto view = CxxUtils::TransformView(data, [](int x) { return x / 10; });

    // When:
    auto it = view.begin();
    UTEST_ASSERT_EQUAL(1, *it);
    ++it;
    UTEST_ASSERT_EQUAL(2, *it);
    ++it;
    UTEST_ASSERT_EQUAL(3, *it);
    ++it;

    // Then:
    UTEST_ASSERT_TRUE(it == view.end());
}

UTEST(TransformIteratorSize)
{
    // Given:
    const std::vector<int> data {10, 20, 30};

    // When:
    auto view = CxxUtils::TransformView(data, [](int x) { return x / 10; });

    // Then:
    UTEST_ASSERT_EQUAL(data.size(), view.size());
}
