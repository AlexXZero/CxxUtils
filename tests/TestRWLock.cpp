#include "UTest.hpp"
#include <CxxUtils/rwlock.h>

UTEST(TestReadLock)
{
    // Given:
    CxxUtils::rwlock lock;

    // When:
    lock.rdlock();

    // Then:
    UTEST_ASSERT_TRUE(lock.try_rdlock());
    UTEST_ASSERT_FALSE(lock.try_wrlock());
    lock.unlock();
}

UTEST(TestWriteLock)
{
    // Given:
    CxxUtils::rwlock lock;

    // When:
    lock.wrlock();

    // Then:
    UTEST_ASSERT_FALSE(lock.try_rdlock());
    UTEST_ASSERT_FALSE(lock.try_wrlock());
    lock.unlock();
}
