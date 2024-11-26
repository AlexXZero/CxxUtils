#ifndef CXX_UTILS_SIGTERM_H
#define CXX_UTILS_SIGTERM_H

#include "logger.h"
#include "exception.h"
#include "stacktrace.h"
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
     * @brief Initializes error handling mechanisms for the application.
     *
     * This method sets up custom handlers for `std::terminate` and `SIGSEGV`
     * signals. The handlers capture stack traces and log error information to
     * facilitate debugging when a critical error or unhandled exception occurs.
     *
     * This method should be called at the application's startup to ensure
     * consistent error handling behavior.
     */
    static void initErrorHandling() {
        std::set_terminate([](){
            LogError("Terminate! In-place stack trace:");
            std::cerr << StackTrace();

            try {
                if (std::exception_ptr pException{std::current_exception()}) {
                    std::rethrow_exception(pException);
                }
            } catch (const Exception& ex) {
                LogError("Terminate: unhandled exception: %s", ex.what());
                std::cerr << ex.stacktrace();
            } catch (const std::exception& ex) {
                LogError("Terminate: unhandled exception: %s", ex.what());
            } catch (...) {
                LogError("Terminate: Unknown exception caught\n");
            }
            std::abort();
        });
        std::signal(SIGSEGV, [](int){
            LogError("Segmentation fault");
            std::cerr << StackTrace();
            std::abort();
        });
    }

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
