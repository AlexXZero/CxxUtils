#ifndef CXX_UTILS_SIGTERM_H
#define CXX_UTILS_SIGTERM_H

#include <condition_variable>
#include <optional>
#include <atomic>
#include <mutex>
#include <csignal>
#include <cassert>

namespace CxxUtils {

class TerminationSignal {
public:
    /**
     * @brief Waits for the SIGTERM or SIGINT signal to be received.
     *
     * This function sets up signal handlers for SIGTERM and SIGINT, and then waits until one of
     * these signals is received.
     *
     * @note This function is blocking and will only return after a SIGTERM or SIGINT signal is received.
     */
    static void wait() {
        auto& instance = getInstance();
        std::unique_lock<std::mutex> lock(instance.m_mutex);

        if (!instance.m_registrator.has_value()) {
            instance.m_registrator.emplace();
        }

        instance.m_cv.wait(lock, [&instance] { return instance.m_terminatedFlag.load(); });
    }

private:
    class Registrator {
    public:
        // Constructor that registers signal handlers
        Registrator()
            : m_oldSigtermHandler(std::signal(SIGTERM, &TerminationSignal::signalHandler))
            , m_oldSigintHandler(std::signal(SIGINT, &TerminationSignal::signalHandler)) {}

        // Destructor to restore the previous signal handlers
        ~Registrator() {
            std::signal(SIGTERM, m_oldSigtermHandler);
            std::signal(SIGINT, m_oldSigintHandler);
        }

        void processOldHandlers(int signal) {
            if (signal == SIGTERM && m_oldSigtermHandler != SIG_DFL) {
                (*m_oldSigtermHandler)(signal);
            }
            if (signal == SIGINT && m_oldSigintHandler != SIG_DFL) {
                (*m_oldSigintHandler)(signal);
            }
        }

    private:
        // Stores previous handlers to restore during destruction
        using SignalHandler = void (*)(int);
        SignalHandler m_oldSigtermHandler;
        SignalHandler m_oldSigintHandler;
    };

    static void signalHandler(int signal) {
        auto& instance = getInstance();
        assert(instance.m_registrator.has_value());
        if (signal == SIGTERM || signal == SIGINT) {
            instance.m_terminatedFlag.store(true);
            instance.m_cv.notify_all();
        }
        instance.m_registrator.value().processOldHandlers(signal);
        instance.m_registrator.reset();
    }

    static TerminationSignal& getInstance() {
        static TerminationSignal instance;
        return instance;
    }

private:
    std::optional<Registrator> m_registrator;
    std::atomic<bool> m_terminatedFlag {false};
    std::condition_variable m_cv;
    std::mutex m_mutex;
};

}

#endif // CXX_UTILS_SIGTERM_H
