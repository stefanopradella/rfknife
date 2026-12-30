#include "app/app_session.hpp"

#include "app/live_session.hpp"
#include "app/stderr_redirect.hpp"

#include <iostream>

AppSession::AppSession(const ProgramOptions& options)
    : m_options(options) {}

void AppSession::runLive(bool autostart) {
    StderrRedirect redirect(m_options.logFilename);
    LiveSession liveSession(*this, m_options);
    m_printHandler = std::bind_front(&LiveSession::printToLive, &liveSession);
    try {
        if (autostart) {
            startLive();
        }
        liveSession.run();
    } catch (...) {
        m_printHandler = &AppSession::printToStdout;
        throw;
    }

    m_printHandler = &AppSession::printToStdout;
}

void AppSession::printToStdout(std::string message) {
    std::cout << message << "\n";
}

void AppSession::print(std::string message) {
    m_printHandler(std::move(message));
}

bool AppSession::liveStarted() const {
    return m_isStarted;
}

void AppSession::requestRetune(std::uint32_t frequency) {
    std::lock_guard lock(m_IQMutex);
    m_pendingFrequency = frequency;
}

void AppSession::updateLiveDisplay(LiveDisplayData& display) {
    display.audioSampleRate = m_isStarted ? m_audioFormat.sampleRate : 0;
    if (display.showStats) {
        display.stats = m_stats.snapshot();
        {
            std::lock_guard lock(m_IQMutex);
            display.IQQueueDepth = m_IQQueue.size();
        }
        {
            std::lock_guard lock(m_audioMutex);
            display.audioQueueDepth = m_audioQueue.size();
        }
    }
}

/* Lock the mutex and check if a worker error has been thrown */
bool AppSession::hasWorkerError() {
    std::lock_guard lock(m_errorMutex);
    return static_cast<bool> (m_workerError);
}

/* If any worker has errored, clean the saved error and rethrow.
This method is also used as a cleanup routine before starting new operation. */
void AppSession::rethrowWorkerError() {
    if (m_workerError) {
        const auto error = m_workerError;
        m_workerError = nullptr;
        std::rethrow_exception(error);
    }
}

void AppSession::resetliveStats() {
    m_stats.reset();
}