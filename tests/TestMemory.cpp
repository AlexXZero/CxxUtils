#include "UTest.hpp"
#include <CxxUtils/memory.h>

// Instance compile-time tests:
static_assert(sizeof(CxxUtils::Reference<std::vector<int>>) == sizeof(uintptr_t));
static_assert(std::is_same_v<CxxUtils::Instance<uint64_t>, CxxUtils::Instance<uint64_t, CxxUtils::StoragePolicy::HeapLess>>);
static_assert(!std::is_same_v<CxxUtils::Instance<uint64_t, CxxUtils::StoragePolicy::StoreInHeap>, CxxUtils::Instance<uint64_t, CxxUtils::StoragePolicy::HeapLess>>);
static_assert(std::is_same_v<CxxUtils::Instance<std::array<uint64_t, 1000>>, CxxUtils::Instance<std::array<uint64_t, 1000>, CxxUtils::StoragePolicy::StoreInHeap>>);
class AbstractInstance {virtual void f() = 0;};
static_assert(std::is_same_v<CxxUtils::Instance<AbstractInstance>, CxxUtils::Instance<AbstractInstance, CxxUtils::StoragePolicy::StoreInHeap>>);

UTEST(EmptySharedPtr)
{
    // Given:
    CxxUtils::SharedPtr<int> sharedPtr;

    // Then:
    UTEST_ASSERT_TRUE(sharedPtr == nullptr);
    UTEST_ASSERT_TRUE(sharedPtr.get() == nullptr);
}

UTEST(InitializedSharedPtr)
{
    // Given:
    CxxUtils::SharedPtr<int> sharedPtr = std::make_shared<int>(123);

    // Then:
    UTEST_ASSERT_TRUE(sharedPtr != nullptr);
    UTEST_ASSERT_TRUE(sharedPtr.get() != nullptr);
    UTEST_ASSERT_TRUE(*sharedPtr == 123);
}

UTEST(SharedPtrVector)
{
    // Given:
    CxxUtils::SharedPtr<std::vector<int>> sharedPtr = std::make_shared<std::vector<int>>();

    // When:
    sharedPtr->emplace_back(456);

    // Then:
    UTEST_ASSERT_TRUE(sharedPtr != nullptr);
    UTEST_ASSERT_TRUE(sharedPtr.get() != nullptr);
    UTEST_ASSERT_TRUE(sharedPtr->back() == 456);
    UTEST_ASSERT_TRUE((*sharedPtr).back() == 456);
}

UTEST(WeakPtrVector)
{
    // Given:
    CxxUtils::SharedPtr<std::vector<int>> sharedPtr = std::make_shared<std::vector<int>>();
    CxxUtils::WeakPtr<std::vector<int>> weakPtr = sharedPtr;

    // When:
    weakPtr->emplace_back(456);

    // Then:
    UTEST_ASSERT_TRUE(!weakPtr.expired());
    UTEST_ASSERT_TRUE(weakPtr.get() != nullptr);
    UTEST_ASSERT_TRUE(weakPtr->back() == 456);
    UTEST_ASSERT_TRUE((*weakPtr).back() == 456);
}

UTEST(UniquePtrVector)
{
    // Given:
    CxxUtils::UniquePtr<std::vector<int>> uniquePtr = std::make_unique<std::vector<int>>();

    // When:
    uniquePtr->emplace_back(456);

    // Then:
    UTEST_ASSERT_TRUE(uniquePtr != nullptr);
    UTEST_ASSERT_TRUE(uniquePtr.get() != nullptr);
    UTEST_ASSERT_TRUE(uniquePtr->back() == 456);
    UTEST_ASSERT_TRUE((*uniquePtr).back() == 456);
}

UTEST(InstanceVector)
{
    // Given:
    CxxUtils::Instance<std::vector<int>> instance;
    std::vector<int>& instanceRef = instance;

    // When:
    instance->emplace_back(456);

    // Then:
    UTEST_ASSERT_TRUE(instance->back() == 456);
    UTEST_ASSERT_TRUE((*instance).back() == 456);
    UTEST_ASSERT_TRUE(instanceRef.back() == 456);
}

UTEST(ReferenceVector)
{
    // Given:
    CxxUtils::Instance<std::vector<int>> instance;
    CxxUtils::Reference<std::vector<int>> instanceRef = instance;

    // When:
    instance->emplace_back(456);

    // Then:
    UTEST_ASSERT_TRUE(instanceRef->back() == 456);
    UTEST_ASSERT_TRUE((*instanceRef).back() == 456);
}

UTEST(TestMemory)
{
    // Then:
    UTEST_ASSERT_TRUE(true);
}
