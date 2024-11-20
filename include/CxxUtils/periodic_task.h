#ifndef CXX_UTILS_PERIODIC_TASK_H
#define CXX_UTILS_PERIODIC_TASK_H

#include <mutex>
#include <chrono>
#include <optional>
#include <functional>
#include "memory.h"
#include "enum_flags.h"

namespace CxxUtils {

class PeriodicTaskWorker;

class PeriodicTask {
public:
    enum class Flags : uint8_t {
        None                = 0,
        /// Schedule the task to run at fixed intervals, independent of execution time
        FixedInterval       = 0,
        /// Schedule the task to run at intervals based on the previous execution's start time
        FloatingInterval    = 1 << 0,
    };

    PeriodicTask(std::chrono::milliseconds period, EnumFlags<Flags> flags = {});
    virtual ~PeriodicTask();

    void start();
    void stop();

private:
    virtual void onExecute() = 0;
    virtual void onStart() {} // to be called before start
    virtual void onStop() {}  // to be called after stop

    // Disable copy and move semantics
    PeriodicTask(const PeriodicTask&) = delete;
    PeriodicTask& operator=(const PeriodicTask&) = delete;
    PeriodicTask(PeriodicTask&&) noexcept = delete;
    PeriodicTask& operator=(PeriodicTask&&) noexcept = delete;

private:
    friend PeriodicTaskWorker;
    EnumFlags<Flags> m_flags;
    std::chrono::milliseconds m_period;
    std::chrono::time_point<std::chrono::steady_clock> m_nextExecution;
    std::optional<Reference<PeriodicTaskWorker>> m_worker;
};

class PeriodicFunction final : public PeriodicTask {
public:
    PeriodicFunction(std::chrono::milliseconds period, std::function<void()>&& f, EnumFlags<Flags> flags = {})
        : PeriodicTask(period, flags), f(std::move(f)) { assert(this->f); }
    ~PeriodicFunction() final = default;

private:
    void onExecute() final { f(); }

private:
    std::function<void()> f;
};

}

#endif // CXX_UTILS_PERIODIC_TASK_H
