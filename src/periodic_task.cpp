#include "CxxUtils/periodic_task.h"
#include <set>
#include <mutex>
#include <thread>
#include <atomic>
#include <condition_variable>
#include <algorithm>
#include <cassert>

using namespace CxxUtils;

class CxxUtils::PeriodicTaskWorker {
public:
    PeriodicTaskWorker() {
        m_running = true;
        m_thread = std::thread([this] { run(); });
    }
    ~PeriodicTaskWorker() {
        if (m_running) {
            {
                std::lock_guard<std::mutex> lock(m_mutex);
                m_running = false;
            }
            m_cv.notify_all();
            m_thread.join();
        }
    }

    void push(Reference<PeriodicTask> task) {
        task->m_nextExecution = std::chrono::steady_clock::now() + task->m_period;
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            m_tasks.insert(task);
        }
        m_cv.notify_all();
    }
    void pop(Reference<PeriodicTask> task) {
        std::lock_guard<std::mutex> lock(m_mutex);
        auto it = m_tasks.find(task);
        if (it != m_tasks.end()) {
            m_tasks.erase(it);
        }
    }

    std::size_t getTaskCount() const {
        //std::lock_guard<std::mutex> lock(m_mutex);
        return m_tasks.size();
    }

private:
    struct TaskComparator {
        bool operator()(Reference<PeriodicTask> lhs, Reference<PeriodicTask> rhs) const {
            return lhs->m_nextExecution < rhs->m_nextExecution;
        }
    };

    void run() {
        while (m_running) {
            std::unique_lock<std::mutex> lock(m_mutex);

            if (m_tasks.empty()) {
                m_cv.wait(lock, [this] { return !m_running || !m_tasks.empty(); });
            } else {
                auto now = std::chrono::steady_clock::now();
                auto nextTaskIt = m_tasks.begin();
                auto task = *nextTaskIt;

                if (task->m_nextExecution > now) {
                    m_cv.wait_until(lock, task->m_nextExecution, [this, task] {
                        return !m_running || !m_tasks.empty() || task != *m_tasks.begin();
                    });
                } else {
                    m_tasks.erase(nextTaskIt);
                    if (task->m_flags.contains(PeriodicTask::Flags::FloatingInterval)) {
                        task->m_nextExecution = now + task->m_period;
                    } else {
                        task->m_nextExecution += task->m_period;
                    }
                    m_tasks.insert(task);
                    lock.unlock();
                    task->onExecute();
                    lock.lock();
                }
            }
        }
    }

private:
    std::mutex m_mutex;
    std::thread m_thread;
    std::atomic<bool> m_running;
    std::condition_variable m_cv;
    std::multiset<Reference<PeriodicTask>, TaskComparator> m_tasks;
};

namespace {

static PeriodicTaskWorker& findLeastLoadedWorker()
{
    static std::vector<PeriodicTaskWorker> workers(std::thread::hardware_concurrency());
    assert(!workers.empty());
    return *std::min_element(workers.begin(), workers.end(),
            [](const auto& lhs, const auto& rhs) { return lhs.getTaskCount() < rhs.getTaskCount(); });
}

}

PeriodicTask::PeriodicTask(std::chrono::milliseconds period, EnumFlags<Flags> flags)
    : m_flags(flags), m_period(period) {}

PeriodicTask::~PeriodicTask()
{
    if (m_worker.has_value()) {
        stop();
    }
}

void PeriodicTask::start()
{
    assert(!m_worker.has_value());
    onStart();
    m_worker = findLeastLoadedWorker();
    m_worker.value()->push(*this);
}

void PeriodicTask::stop()
{
    assert(m_worker.has_value());
    m_worker.value()->pop(*this);
    m_worker = std::nullopt;
    onStop();
}
