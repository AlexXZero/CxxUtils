#include "UTest.hpp"
#include <CxxUtils/memory.h>
#include <array>

// Instance compile-time tests:
static_assert(sizeof(CxxUtils::Reference<std::vector<int>>) == sizeof(uintptr_t));
static_assert(std::is_same_v<CxxUtils::Instance<uint64_t>, CxxUtils::Instance<uint64_t, CxxUtils::StoragePolicy::HeapLess>>);
static_assert(!std::is_same_v<CxxUtils::Instance<uint64_t, CxxUtils::StoragePolicy::StoreInHeap>, CxxUtils::Instance<uint64_t, CxxUtils::StoragePolicy::HeapLess>>);
static_assert(std::is_same_v<CxxUtils::Instance<std::array<uint64_t, 1000>>, CxxUtils::Instance<std::array<uint64_t, 1000>, CxxUtils::StoragePolicy::StoreInHeap>>);
class AbstractInstance {virtual void f() = 0;};
static_assert(std::is_same_v<CxxUtils::Instance<AbstractInstance>, CxxUtils::Instance<AbstractInstance, CxxUtils::StoragePolicy::StoreInHeap>>);

//================ SharedPtr ================//
static_assert(sizeof(CxxUtils::SharedPtr<int>) == sizeof(std::shared_ptr<int>));
static_assert(sizeof(CxxUtils::SharedPtr<std::vector<int>>) == sizeof(std::shared_ptr<std::vector<int>>));

UTEST(SharedPtrDefault)
{
    // Given:
    CxxUtils::SharedPtr<int> ptr;

    // Then:
    UTEST_ASSERT_NULL(ptr);
    UTEST_ASSERT_NULL(ptr.get());
    UTEST_ASSERT_EQUAL(0, ptr.use_count());
}

UTEST(SharedPtrMakeShared)
{
    // Given:
    CxxUtils::SharedPtr<int> ptr = std::make_shared<int>(42);

    // Then:
    UTEST_ASSERT_NOT_NULL(ptr);
    UTEST_ASSERT_EQUAL(42, *ptr);
    UTEST_ASSERT_EQUAL(1, ptr.use_count());
}

UTEST(SharedPtrCopy)
{
    // Given:
    CxxUtils::SharedPtr<int> ptr1 = std::make_shared<int>(7);

    // When:
    CxxUtils::SharedPtr<int> ptr2 = ptr1;

    // Then:
    UTEST_ASSERT_EQUAL(2, ptr1.use_count());
    UTEST_ASSERT_EQUAL(2, ptr2.use_count());
    UTEST_ASSERT_EQUAL(ptr1, ptr2);
    UTEST_ASSERT_EQUAL(*ptr1, *ptr2);
}

UTEST(SharedPtrMove)
{
    // Given:
    CxxUtils::SharedPtr<int> ptr1 = std::make_shared<int>(99);

    // When:
    CxxUtils::SharedPtr<int> ptr2 = std::move(ptr1);

    // Then:
    UTEST_ASSERT_NULL(ptr1);
    UTEST_ASSERT_NOT_NULL(ptr2);
    UTEST_ASSERT_EQUAL(*ptr2, 99);
}

UTEST(SharedPtrReset)
{
    // Given:
    CxxUtils::SharedPtr<int> ptr = std::make_shared<int>(55);

    // When:
    ptr.reset();

    // Then:
    UTEST_ASSERT_NULL(ptr);
}

UTEST(SharedPtrSwap)
{
    // Given:
    CxxUtils::SharedPtr<int> ptr = std::make_shared<int>(55);
    CxxUtils::SharedPtr<int> other;

    // When:
    ptr.swap(other);

    // Then:
    UTEST_ASSERT_NULL(ptr);
    UTEST_ASSERT_NOT_NULL(other);
    UTEST_ASSERT_EQUAL(*other, 55);
}

UTEST(SharedPtrVector)
{
    // Given:
    CxxUtils::SharedPtr<std::vector<int>> sharedPtr = std::make_shared<std::vector<int>>();

    // When:
    sharedPtr->emplace_back(456);

    // Then:
    UTEST_ASSERT_NOT_NULL(sharedPtr);
    UTEST_ASSERT_NOT_NULL(sharedPtr.get());
    UTEST_ASSERT_EQUAL(456, sharedPtr->back());
    UTEST_ASSERT_EQUAL(456, (*sharedPtr).back());
}

UTEST(SharedPtrAliasing)
{
    // Given:
    CxxUtils::SharedPtr<std::vector<int>> vec = std::make_shared<std::vector<int>>(3);
    int* raw = &(*vec)[1];
    CxxUtils::SharedPtr<int> aliasPtr(vec, raw);

    // Then:
    UTEST_ASSERT_NOT_NULL(aliasPtr);
    UTEST_ASSERT_EQUAL(aliasPtr.get(), raw);
    UTEST_ASSERT_EQUAL(2, vec.use_count()); // original + alias
}

//================ WeakPtr ================//
static_assert(sizeof(CxxUtils::WeakPtr<int>) == sizeof(std::weak_ptr<int>));
static_assert(sizeof(CxxUtils::WeakPtr<std::vector<int>>) == sizeof(std::weak_ptr<std::vector<int>>));

UTEST(WeakPtrDefault)
{
    // Given:
    CxxUtils::WeakPtr<int> weak;

    // Then:
    UTEST_ASSERT_TRUE(weak.expired());
}

UTEST(WeakPtrLock)
{
    // Given:
    auto shared = std::make_shared<int>(789);
    CxxUtils::WeakPtr<int> weak = shared;

    // When:
    UTEST_ASSERT_FALSE(weak.expired());
    auto locked = weak.lock();

    // Then:
    UTEST_ASSERT_NOT_NULL(locked);
    UTEST_ASSERT_EQUAL(789, *locked);
}

UTEST(WeakPtrExpired)
{
    // Given:
    std::weak_ptr<int> weak;

    // When:
    {
        auto shared = std::make_shared<int>(111);
        weak = shared;
    }

    // Then:
    UTEST_ASSERT_TRUE(weak.expired());
    UTEST_ASSERT_NULL(weak.lock());
}

UTEST(WeakPtrVector)
{
    // Given:
    CxxUtils::SharedPtr<std::vector<int>> sharedPtr = std::make_shared<std::vector<int>>();
    CxxUtils::WeakPtr<std::vector<int>> weakPtr = sharedPtr;

    // When:
    weakPtr->emplace_back(456);

    // Then:
    UTEST_ASSERT_FALSE(weakPtr.expired());
    UTEST_ASSERT_NOT_NULL(weakPtr.get());
    UTEST_ASSERT_EQUAL(456, weakPtr->back());
    UTEST_ASSERT_EQUAL(456, (*weakPtr).back());
}

//================ UniquePtr ================//
static_assert(sizeof(CxxUtils::UniquePtr<int>) == sizeof(std::unique_ptr<int>));
static_assert(sizeof(CxxUtils::UniquePtr<std::vector<int>>) == sizeof(std::unique_ptr<std::vector<int>>));

UTEST(UniquePtrDefault)
{
    // Given:
    CxxUtils::UniquePtr<int> ptr;

    // Then:
    UTEST_ASSERT_NULL(ptr);
    UTEST_ASSERT_NULL(ptr.get());
}

UTEST(UniquePtrMakeUnique)
{
    // Given:
    CxxUtils::UniquePtr<int> ptr = std::make_unique<int>(123);

    // Then:
    UTEST_ASSERT_NOT_NULL(ptr);
    UTEST_ASSERT_EQUAL(123, *ptr);
}

UTEST(UniquePtrMove)
{
    // Given:
    CxxUtils::UniquePtr<int> ptr1 = std::make_unique<int>(456);
    CxxUtils::UniquePtr<int> ptr2 = std::move(ptr1);

    UTEST_ASSERT_NULL(ptr1);
    UTEST_ASSERT_NOT_NULL(ptr2);
    UTEST_ASSERT_EQUAL(456, *ptr2);
}

UTEST(UniquePtrReleaseThenReset)
{
    // Given:
    CxxUtils::UniquePtr<int> ptr = std::make_unique<int>(77);

    // When:
    int* raw = ptr.release();

    // Then:
    UTEST_ASSERT_NULL(ptr);
    UTEST_ASSERT_NOT_NULL(raw);
    UTEST_ASSERT_EQUAL(*raw, 77);

    // Clean up manually:
    delete raw;

    // Reset:
    ptr.reset(new int(88));
    UTEST_ASSERT_EQUAL(*ptr, 88);
}

UTEST(UniquePtrVector)
{
    // Given:
    CxxUtils::UniquePtr<std::vector<int>> uniquePtr = std::make_unique<std::vector<int>>();

    // When:
    uniquePtr->emplace_back(456);

    // Then:
    UTEST_ASSERT_NOT_NULL(uniquePtr);
    UTEST_ASSERT_NOT_NULL(uniquePtr.get());
    UTEST_ASSERT_EQUAL(456, uniquePtr->back());
    UTEST_ASSERT_EQUAL(456, (*uniquePtr).back());
}

UTEST(UniquePtrWithCustomDeleter)
{
    // Given:
    bool deleted = false;
    auto deleter = [&](int* p) { delete p; deleted = true; };

    {
        CxxUtils::UniquePtr<int, decltype(deleter)> ptr(new int(100), deleter);
        UTEST_ASSERT_EQUAL(*ptr, 100);
    }

    // Then:
    UTEST_ASSERT_TRUE(deleted);
}

//================ NotNull ================//

UTEST(NotNullMakeShared)
{
    // Given:
    CxxUtils::NotNull<CxxUtils::SharedPtr<int>> ptr = std::make_shared<int>(42);

    // Then:
    UTEST_ASSERT_NOT_NULL(ptr.get());
    UTEST_ASSERT_EQUAL(42, *ptr);
    UTEST_ASSERT_EQUAL(1, ptr.underlying().use_count());
}

UTEST(NotNullMakeUnique)
{
    // Given:
    CxxUtils::NotNull<CxxUtils::UniquePtr<int>> ptr = std::make_unique<int>(123);

    // Then:
    UTEST_ASSERT_NOT_NULL(ptr.get());
    UTEST_ASSERT_EQUAL(123, *ptr);
}

UTEST(NotNullCopy)
{
    // Given:
    CxxUtils::SharedPtr<int> ptr1 = std::make_shared<int>(7);

    // When:
    CxxUtils::NotNull<CxxUtils::SharedPtr<int>> ptr2 = ptr1;

    // Then:
    UTEST_ASSERT_EQUAL(2, ptr1.use_count());
    UTEST_ASSERT_EQUAL(2, ptr2.underlying().use_count());
    UTEST_ASSERT_TRUE(ptr1 == ptr2);
    UTEST_ASSERT_EQUAL(*ptr1, *ptr2);
}

UTEST(NotNullCopySameAssignment)
{
    // Given:
    CxxUtils::NotNull<CxxUtils::SharedPtr<int>> ptr1 = std::make_shared<int>(8);

    // When:
    CxxUtils::NotNull<CxxUtils::SharedPtr<int>> ptr2 = ptr1;

    // Then:
    UTEST_ASSERT_EQUAL(2, ptr1.underlying().use_count());
    UTEST_ASSERT_EQUAL(2, ptr2.underlying().use_count());
    UTEST_ASSERT_TRUE(ptr1 == ptr2);
    UTEST_ASSERT_EQUAL(*ptr1, *ptr2);
}

UTEST(NotNullCopyAnotherAssignment)
{
    // Given:
    struct A { int m_a; A(int a):m_a{a}{} bool operator==(const A& a) { return m_a == a.m_a; } };
    struct B : public A { B(int a):A{a}{} };
    CxxUtils::NotNull<CxxUtils::SharedPtr<B>> ptr1 = std::make_shared<B>(8);

    // When:
    CxxUtils::NotNull<CxxUtils::SharedPtr<A>> ptr2 = ptr1;

    // Then:
    UTEST_ASSERT_EQUAL(2, ptr1.underlying().use_count());
    UTEST_ASSERT_EQUAL(2, ptr2.underlying().use_count());
    UTEST_ASSERT_TRUE(ptr1 == ptr2);
    UTEST_ASSERT_TRUE(*ptr1 == *ptr2);
}

UTEST(NotNullMove)
{
    // Given:
    CxxUtils::UniquePtr<int> ptr1 = std::make_unique<int>(99);

    // When:
    CxxUtils::NotNull<CxxUtils::UniquePtr<int>> ptr2 = std::move(ptr1);

    // Then:
    UTEST_ASSERT_NULL(ptr1);
    UTEST_ASSERT_NOT_NULL(ptr2.get());
    UTEST_ASSERT_EQUAL(*ptr2, 99);
}

UTEST(NotNullSwap)
{
    // Given:
    CxxUtils::NotNull<CxxUtils::UniquePtr<int>> ptr = std::make_unique<int>(55);
    CxxUtils::UniquePtr<int> other = std::make_unique<int>(8);

    // When:
    ptr.swap(other);

    // Then:
    UTEST_ASSERT_NOT_NULL(ptr.get());
    UTEST_ASSERT_NOT_NULL(other);
    UTEST_ASSERT_EQUAL(*ptr, 8);
    UTEST_ASSERT_EQUAL(*other, 55);
}

UTEST(NotNullVector)
{
    // Given:
    CxxUtils::NotNull<CxxUtils::SharedPtr<std::vector<int>>> ptr = std::make_shared<std::vector<int>>();

    // When:
    ptr->emplace_back(456);

    // Then:
    UTEST_ASSERT_NOT_NULL(ptr.get());
    UTEST_ASSERT_EQUAL(456, ptr->back());
    UTEST_ASSERT_EQUAL(456, (*ptr).back());
}

//================ Instance ================//

UTEST(InstanceVector)
{
    // Given:
    CxxUtils::Instance<std::vector<int>> instance;
    std::vector<int>& instanceRef = instance;

    // When:
    instance->emplace_back(456);

    // Then:
    UTEST_ASSERT_EQUAL(456, instance->back());
    UTEST_ASSERT_EQUAL(456, (*instance).back());
    UTEST_ASSERT_EQUAL(456, instanceRef.back());
}

UTEST(ReferenceVector)
{
    // Given:
    CxxUtils::Instance<std::vector<int>> instance;
    CxxUtils::Reference<std::vector<int>> instanceRef = instance;

    // When:
    instance->emplace_back(456);

    // Then:
    UTEST_ASSERT_EQUAL(456, instanceRef->back());
    UTEST_ASSERT_EQUAL(456, (*instanceRef).back());
}
