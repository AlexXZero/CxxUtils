#include "fff.h"
#include "UTest.hpp"
#include <CxxUtils/periodic_task.h>
#include <thread>

DEFINE_FFF_GLOBALS

using namespace std::chrono_literals;

FAKE_VOID_FUNC(TestFunc);

UTEST(NotStartedPeriodicTask)
{
    // Given:
    RESET_FAKE(TestFunc);
    CxxUtils::PeriodicFunction task(100ms, TestFunc);

    // When:
    std::this_thread::sleep_for(350ms);

    // Then:
    UTEST_ASSERT_EQUAL(0u, TestFunc_fake.call_count);
}

UTEST(StartedPeriodicTask)
{
    // Given:
    RESET_FAKE(TestFunc);
    CxxUtils::PeriodicFunction task(100ms, TestFunc);

    // When:
    task.start();
    std::this_thread::sleep_for(350ms);
    task.stop();

    // Then:
    UTEST_ASSERT_EQUAL(3u, TestFunc_fake.call_count);
}

UTEST(StoppedPeriodicTask)
{
    // Given:
    RESET_FAKE(TestFunc);
    CxxUtils::PeriodicFunction task(100ms, TestFunc);

    // When:
    task.start();
    std::this_thread::sleep_for(125ms);
    task.stop();
    std::this_thread::sleep_for(150ms);
    task.start();
    std::this_thread::sleep_for(125ms);
    task.stop();

    // Then:
    UTEST_ASSERT_EQUAL(2u, TestFunc_fake.call_count);
}

UTEST(PeriodicTaskBenchMark)
{
    // Given:
    RESET_FAKE(TestFunc);
    TestFunc_fake.custom_fake = []{ std::this_thread::sleep_for(9ms); };
    std::vector<std::unique_ptr<CxxUtils::PeriodicFunction>> tasks;
    for (size_t i = 0; i < std::thread::hardware_concurrency(); i++) {
        tasks.emplace_back(std::make_unique<CxxUtils::PeriodicFunction>(10ms, TestFunc));
    }

    // When:
    for (auto& task : tasks) {
        task->start();
    }
    std::this_thread::sleep_for(500ms);
    for (auto& task : tasks) {
        task->stop();
    }

    // Then:
    UTEST_ASSERT_INT_WITHIN(100u, std::thread::hardware_concurrency() * 50u, TestFunc_fake.call_count);
}
