#include "app/app_session.hpp"

#include "app/live_session.hpp"
#include "app/stderr_redirect.hpp"

#include <iostream>

AppSession::AppSession(const ProgramOptions& options)
    : m_options(options) {}

void AppSession::runLive(bool autostart) {
    StderrRedirect redirect(m_options.logFilename);
    LiveSession liveSession(*this, m_options, m_captureThread, m_source);
    if (autostart) {
        liveSession.start();
    }
    liveSession.run();
}

void AppSession::print(std::string message) {
    std::cout << message << "\n";
}
