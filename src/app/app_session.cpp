#include "app/app_session.hpp"

#include "app/live_session.hpp"
#include "app/stderr_redirect.hpp"

#include <iostream>

AppSession::AppSession(const ProgramOptions& options)
    : m_options(options) {}

void AppSession::runLive(bool autostart) {
    StderrRedirect redirect(m_options.logFilename);
    LiveSession liveSession(*this, m_options, m_captureThread, m_source);
    m_printHandler = std::bind_front(&LiveSession::printToLive, &liveSession);
    try {
        if (autostart) {
            liveSession.start();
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