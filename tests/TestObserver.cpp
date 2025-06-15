#include "UTest.hpp"
#include <CxxUtils/observer.h>

#include "fff.h"

DEFINE_FFF_GLOBALS

FAKE_VOID_FUNC(TestFunc);


UTEST(Observers_DefaultConstructor)
{
    // Given:
    CxxUtils::ObserverList<std::function<void(int)>> observers;

    // Then:
    UTEST_ASSERT_EQUAL(0u, observers.count());
}

UTEST(Observers_Registration)
{
    // Given:
    CxxUtils::ObserverList<std::function<void(int)>> observers;

    // When:
    auto tokenA = observers.set([](int) {});
    auto tokenB = observers.set([](int) {});

    // Then:
    UTEST_ASSERT_EQUAL(2u, observers.count());
}

UTEST(Observers_Deregistration)
{
    // Given:
    CxxUtils::ObserverList<std::function<void(int)>> observers;

    // When:
    {
        auto tokenA = observers.set([](int) {});
        auto tokenB = observers.set([](int) {});
        UTEST_ASSERT_EQUAL(2u, observers.count()); // check count before
    }

    // Then: observers go out of scope, handlers should expire
    UTEST_ASSERT_EQUAL(0u, observers.count());
}

UTEST(Observers_DeregistrationUsingTokenReset)
{
    // Given:
    CxxUtils::ObserverList<std::function<void(int)>> observers;
    auto tokenA = observers.set([](int) {});
    auto tokenB = observers.set([](int) {});
    UTEST_ASSERT_EQUAL(2u, observers.count());

    // When:
    tokenA.reset();

    // Then:
    UTEST_ASSERT_EQUAL(1u, observers.count());
}

UTEST(Observers_SimpleInvoking)
{
    // Given:
    CxxUtils::ObserverList<std::function<void(int)>> observers;
    int resultA = 0;
    int resultB = 0;
    auto tokenA = observers.set([&resultA](int value) { resultA = value + 1; });
    auto tokenB = observers.set([&resultB](int value) { resultB = value + 2; });

    // When: Notify with value
    observers.notify(5);

    // Then: Both observers are triggered
    UTEST_ASSERT_EQUAL(6, resultA);
    UTEST_ASSERT_EQUAL(7, resultB);
}

UTEST(Observers_PreInvoking)
{
    // Given:
    CxxUtils::ObserverList<std::function<void(int)>> observers;
    int resultA = 0;
    int resultB = 0;

    // When: registration after notifying
    observers.notify(5);
    auto tokenA = observers.set([&resultA](int value) { resultA = value + 1; });
    auto tokenB = observers.set([&resultB](int value) { resultB = value + 2; });

    // Then: Non observers are triggered
    UTEST_ASSERT_EQUAL(0, resultA);
    UTEST_ASSERT_EQUAL(0, resultB);
}

UTEST(Observers_PostInvoking)
{
    // Given:
    CxxUtils::ObserverList<std::function<void(int)>> observers;
    int resultA = 0;
    int resultB = 0;

    // When:
    {
        auto tokenA = observers.set([&resultA](int value) { resultA = value + 1; });
        auto tokenB = observers.set([&resultB](int value) { resultB = value + 2; });
        observers.notify(5);
    }
    observers.notify(42);

    // Then: Non observers are triggered after going out of scope
    UTEST_ASSERT_EQUAL(6, resultA);
    UTEST_ASSERT_EQUAL(7, resultB);
}

UTEST(Observers_FunctionPointers)
{
    // Given:
    RESET_FAKE(TestFunc);
    CxxUtils::ObserverList<void(*)()> observers;

    // When:
    CxxUtils::ObserverToken tokenA = observers.set(&TestFunc); // function pointer
    CxxUtils::ObserverToken tokenB = observers.set(TestFunc); // function reference
    observers.notify();

    // Then:
    UTEST_ASSERT_EQUAL(2u, TestFunc_fake.call_count);
}

UTEST(Observers_MultipleNotifyCalls)
{
    // Given:
    CxxUtils::ObserverList<std::function<void(int)>> observers;
    int counter = 0;
    auto token = observers.set([&](int val) { counter += val; });

    // When:
    observers.notify(1);
    observers.notify(2);
    observers.notify(3);

    // Then:
    UTEST_ASSERT_EQUAL(6, counter);
}

UTEST(Observers_Lifetime)
{
    // Given:
    CxxUtils::ObserverList<std::function<void()>> observers;
    CxxUtils::ObserverToken savedToken;
    int callCount = 0;

    // When:
    {
        auto token = observers.set([&callCount] { callCount++; });
        savedToken = std::move(token);

        // When: observer is still alive
        observers.notify();

        // Then: it should be called
        UTEST_ASSERT_EQUAL(1, callCount);
    }

    // Then: Notify again
    observers.notify();
    UTEST_ASSERT_EQUAL(2, callCount);

    // Then: Reset the token and notify one more time
    savedToken.reset();
    observers.notify();
    UTEST_ASSERT_EQUAL(2, callCount); // handler has expired and not called
    UTEST_ASSERT_EQUAL(0u, observers.count());
}

// Ensure observer list behaves correctly when modified from within a handler (e.g., adding/removing observers).
UTEST(Observers_ReentrantAddDuringNotify)
{
    // Given:
    CxxUtils::ObserverList<std::function<void()>> observers;
    CxxUtils::ObserverToken tokenA;
    CxxUtils::ObserverToken tokenB;
    int callCount = 0;

    tokenA = observers.set([&] {
        tokenB = observers.set([&] { callCount++; }); // Add new observer during notify
    });

    // When:
    observers.notify();

    // Then:
    UTEST_ASSERT_EQUAL(1, callCount); // Second observer should be called once in the same notify()
}

UTEST(Observers_RemoveSelfDuringNotify)
{
    // Given:
    CxxUtils::ObserverList<std::function<void()>> observers;
    CxxUtils::ObserverToken tokenA;
    int callCount = 0;

    tokenA = observers.set([&] {
        tokenA.reset(); // Remove self
        callCount++;
    });

    // When:
    observers.notify();

    // Then:
    UTEST_ASSERT_EQUAL(1, callCount); // Should still be called before removal
    UTEST_ASSERT_EQUAL(0u, observers.count());

    // Post check: extra notify will not invoke self-removed observer
    observers.notify();
    UTEST_ASSERT_EQUAL(1, callCount);
}

UTEST(Observers_ExpiredObserversCleanup)
{
    // Given:
    CxxUtils::ObserverList<std::function<void()>> observers;
    {
        auto token = observers.set([] {});
        UTEST_ASSERT_EQUAL(1u, observers.count());
        UTEST_ASSERT_TRUE(observers.hasEntries());
    }

    // When: All expired now, but not cleaned up yet
    UTEST_ASSERT_EQUAL(0u, observers.count());
    UTEST_ASSERT_TRUE(observers.hasEntries());
    observers.notify(); // Should clean them up

    // Then: Now internal list should be empty
    UTEST_ASSERT_EQUAL(0u, observers.count());
    UTEST_ASSERT_FALSE(observers.hasEntries());
}

UTEST(Observers_ManyHandlers)
{
    // Given:
    CxxUtils::ObserverList<std::function<void(int)>> observers;
    int counter = 0;

    std::vector<CxxUtils::ObserverToken> tokens;
    for (int i = 0; i < 1000; ++i) {
        tokens.push_back(observers.set([&counter](int x) { counter += x; }));
    }

    // When:
    observers.notify(1);
    UTEST_ASSERT_EQUAL(1000, counter);
    tokens.clear(); // All observers expired

    // Then:
    observers.notify(1);
    UTEST_ASSERT_EQUAL(1000, counter); // No additional calls
    UTEST_ASSERT_EQUAL(0u, observers.count());
}

UTEST(Observers_TokenReassignment)
{
    // Given:
    CxxUtils::ObserverList<std::function<void()>> observers;
    int counterA = 0;
    int counterB = 0;
    CxxUtils::ObserverToken token = observers.set([&] { ++counterA; });

    // When: First handler is now unreachable
    token = observers.set([&] { ++counterB; });
    observers.notify();

    // Then: Only the second one remains and notified
    UTEST_ASSERT_EQUAL(0, counterA);
    UTEST_ASSERT_EQUAL(1, counterB);
}

UTEST(Observers_ObserverClass)
{
    // Given:
    class iObserver {
    public:
        virtual ~iObserver() = default;
        virtual void observe(int value) = 0;
    };
    class Observer : public iObserver {
    public:
        Observer() = default;
        ~Observer() final = default;
        unsigned counter() const { return m_counter; }

    private:
        Observer(const Observer&) = delete;
        Observer(Observer&&) = delete;
        Observer& operator=(const Observer&) = delete;
        Observer& operator=(Observer&&) = delete;

        void observe(int value) final {
            m_counter += value;
        }

    private:
        unsigned m_counter = 0;
    };
    Observer observer;
    CxxUtils::ObserverList<Observer> observers;

    // When:
    auto token = observers.set(observer);
    observers.notify<&iObserver::observe>(5);
    observers.notify<&iObserver::observe>(3);

    // Then:
    UTEST_ASSERT_EQUAL(8u, observer.counter());
}
