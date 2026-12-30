#pragma once

#include "app/live_ui.hpp"
#include "app/program_options.hpp"

#include <optional>
#include <string>

/* Declare class to avoid includeing all the app_session header for jst this declaration */
class AppSession;

/* Handle the command given by the user. Return 1 if we want to quit the program, otherwise handle
 * the instruction and return 0.
 * CommandResult contains both the exit selection and the command response if any */
struct CommandResult {
    bool exitProgram;
    std::optional<std::string> response;
};

class LiveSession {
 public:
    LiveSession(AppSession& appSession, ProgramOptions& options);
    ~LiveSession();
    void run();
    void start();
    void stop();
    void setStatusMessage(std::string message);
    void printToLive(std::string message);

 private:
    CommandResult dispatchCommand(const std::optional<std::string>& command);

    AppSession& m_appSession;
    LiveUI m_ui;
    LiveDisplayData m_displayData;
    ProgramOptions& m_options;
};
