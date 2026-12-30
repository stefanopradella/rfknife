#include "app/live_session.hpp"
#include "app/app_session.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <exception>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>

/* List of action commands accepted in live mode. See usage in dispatchCommand */
namespace {
constexpr std::array<std::string_view, 7> actionCommands {
    "start",
    "stop",
    "record",
    "quit",
    "q",
    "clear",
    "play",
};
}

/* LiveSession implementation*/
LiveSession::LiveSession(AppSession& appSession, ProgramOptions& options)
    : m_appSession(appSession),
      m_options(options) {}

LiveSession::~LiveSession() {
    m_appSession.stopLive();
}

/* Process a LiveSession command. The return contains both a flag to signal if the program shall be
 * exited, and an optional message to be shown in the LiveUI status bar */
CommandResult LiveSession::dispatchCommand(const std::optional<std::string>& command) {
    if (!command) {
        return {false, std::nullopt};
    }

    m_ui.commandHistory.push(*command);

    try {
        /* Command is a series of name-value pairs, with an optional command before. Try resolving it first, then process options */
        std::istringstream input(*command);
        std::optional<std::string> action;
        std::string name, arg;

        if (!(input >> name)) {
            return {false, std::nullopt};
        }

        /* Start by processing the action. If not found, treat everything as name-value option pairs */
        if (std::ranges::find(actionCommands, name) != actionCommands.end()) {
            action.emplace(name);
            input >> name;
        }

        /* Parse name-value option pairs. Preserve old options for further usage */
        ProgramOptions updated = m_options;
        while (input) {
            if (input >> arg) {
                NameValuePair pair = {name, arg};
                applyOption(updated, pair);
            } else {
                return {false, "No argument found for option "+name};
            }
            input >> name;
        }

        /* Compare updated options and set flags: Then update member with new options */
        const bool frequencyChanged = updated.frequency != m_options.frequency;
        
        /* Handle stats reset via options, this should be made in a proper way */
        const bool resetStats = updated.resetStats != m_options.resetStats;
        updated.resetStats = false;
        
        m_options = std::move(updated);

        /* Apply the action command */
        if (action) {
            if (action == "start") {
                if (m_appSession.liveStarted()) {
                    return {false, "Receiver already started, type stop before starting again"};
                }
                m_appSession.startLive();
            } else if (action == "stop") {
                m_appSession.stopLive();
                m_appSession.rethrowWorkerError();
            } else if (action == "clear") {
                return {false, ""};
            } else if (action == "q" || action == "quit") {
                return {true, std::nullopt};
            } else if (action == "record") {
                m_appSession.stopLive();
                m_appSession.rethrowWorkerError();
                m_appSession.recordBatch();
                return {false, std::nullopt};
            } else if (action == "play") {
                m_appSession.stopLive();
                m_appSession.rethrowWorkerError();
                m_appSession.playBatch();
                return {false, std::nullopt};
            }
        } else {
            if (m_appSession.liveStarted() && frequencyChanged) {
                m_appSession.requestRetune(static_cast<std::uint32_t>(m_options.frequency));
            }
            if (resetStats){
                m_appSession.resetliveStats();
            }
        }
    } catch (const std::exception& error) {
        return {false, error.what()};
    }
    return {false, ""};
}

/* Run live command loop: handle option command line interaction */
void LiveSession::run() {
    auto nextRefresh = std::chrono::steady_clock::now();

    while (true) {
        const auto now = std::chrono::steady_clock::now();
        
        /* Check if we have any error to show, if so update the status bar */
        if (m_appSession.liveStarted() && m_appSession.hasWorkerError()) {
            m_appSession.stopLive();

            try {
                m_appSession.rethrowWorkerError();
            } catch (const std::exception& error) {
                setStatusMessage(error.what());
            }

            nextRefresh = now;
        }
        
        /* Update main UI */        
        if (now >= nextRefresh) {
            m_displayData.frequency = m_options.frequency;
            m_displayData.showStats = m_options.showStats;
            m_displayData.IQSampleRate = m_options.sampleRate;
            m_appSession.updateLiveDisplay(m_displayData);
            m_ui.render(m_displayData);

            nextRefresh = now + std::chrono::milliseconds(100);
        }

        const auto commandResult = dispatchCommand(m_ui.readCommand());
        if (commandResult.exitProgram) {
            break;
        }

        if (commandResult.response.has_value()) {
            setStatusMessage(*commandResult.response);

            /* Force screen refresh instead of waiting the full refresh interval */
            nextRefresh = std::chrono::steady_clock::now();
        }
    }

    m_appSession.stopLive();
    m_appSession.rethrowWorkerError();
}

void LiveSession::setStatusMessage(std::string message) {
    m_displayData.statusMessage = std::move(message);
}

void LiveSession::printToLive(std::string message) {
    setStatusMessage(std::move(message));
    m_ui.render(m_displayData);
}
