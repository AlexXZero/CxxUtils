#include "UTest.hpp"
#include <CxxUtils/reversed.h>
#include <vector>

UTEST(TestSimpleVectorReversion)
{
    // Given:
    const std::vector<int> testSequence = {3, 1, 4, 1, 5, 9};
    const std::vector<int> expectedReversedSequence = {9, 5, 1, 4, 1, 3};

    // When:
    std::vector<int> resultSequence;
    for (const auto e : CxxUtils::reverse(testSequence)) {
        resultSequence.push_back(e);
    }

    // Then:
    UTEST_ASSERT_EQUAL_VECTOR(expectedReversedSequence, resultSequence);
}

UTEST(TestInitializationListReversion)
{
    // Given:
    const auto testSequence = {3, 1, 4, 1, 5, 9};
    const auto expectedReversedSequence = {9, 5, 1, 4, 1, 3};

    // When:
    const auto resultSequence = CxxUtils::reverse(testSequence);

    // Then:
    UTEST_ASSERT_TRUE(std::equal(
            begin(expectedReversedSequence), end(expectedReversedSequence),
            begin(resultSequence), end(resultSequence)
        ));
}
