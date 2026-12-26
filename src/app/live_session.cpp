#include "app/live_session.hpp"
#include "app/app_session.hpp"

#include "app/decoder_factory.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <exception>
#include <mutex>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <thread>
#include <utility>

/* List of action commands accepted in live mode. See usage in dispatchCommand */
namespace {
constexpr std::array<std::string_view, 5> actionCommands {
    "start",
    "stop",
    "record",
    "quit",
    "q",
};
}

/* LiveSession implementation*/
LiveSession::LiveSession(AppSession& appSession,
                         ProgramOptions& options,
                         std::jthread& captureThread,
                         std::optional<RtlSdrSource>& source)
    : m_appSession(appSession),
      m_options(options),
      m_captureThread(captureThread),
      m_source(source) {}

LiveSession::~LiveSession() {
    stop();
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
        m_options = std::move(updated);

        /* Apply the action command */
        if (action) {
            if (action == "start") {
                if (m_isStarted) {
                    return {false, "Receiver already started, type stop before starting again"};
                }
                start();
            } else if (action == "stop") {
                stop();
            } else if (action == "q" || action == "quit") {
                return {true, std::nullopt};
            } else if (action == "record") {
                stop();
                m_appSession.recordBatch();
                return {false, std::nullopt};
            }
        } else {
            if (m_isStarted && frequencyChanged) {
                std::lock_guard lock(m_IQMutex);
                m_pendingFrequency = static_cast<std::uint32_t>(m_options.frequency);
            }
        }
    } catch (const std::exception& error) {
        return {false, error.what()};
    }
    return {false, ""};
}

/* Start the SDR device and audio thread */
void LiveSession::start() {
    try {
        m_isStarted = true;

        /* Initialize live session objects */
        m_decoder = createDecoder(m_options);
        m_audioFormat = m_decoder->audioFormat();

        m_source.emplace(m_options.sampleRate, static_cast<std::uint32_t>(m_options.frequency),
                         m_options.deviceIndex);
        m_audioOutput.emplace(m_audioFormat.sampleRate, m_audioFormat.channels);

        /* Start the threads */
        m_stopping = false;
        m_decodeThread = std::jthread(&LiveSession::decodeLoop, this);
        m_audioThread = std::jthread(&LiveSession::audioLoop, this);
        m_captureThread = std::jthread(&LiveSession::captureLoop, this);
    } catch (...) {
        stop();
        throw;
    }
}

/* Notify thread stop, wait for join and reset queue and device members */
void LiveSession::stop() {

    if (m_isStarted) {
        requestStop();

        if (m_captureThread.joinable()) {
            m_captureThread.join();
        }
        if (m_decodeThread.joinable()) {
            m_decodeThread.join();
        }
        if (m_audioThread.joinable()) {
            m_audioThread.join();
        }

        m_IQQueue.clear();
        m_audioQueue.clear();
        m_pendingFrequency.reset();
        m_audioOutput.reset();
        m_source.reset();
        m_decoder.reset();

        m_isStarted = false;
    }
}

/* Run live command loop: handle option command line interaction */
void LiveSession::run() {
    auto nextRefresh = std::chrono::steady_clock::now();

    while (true) {
        const auto now = std::chrono::steady_clock::now();

        if (now >= nextRefresh) {
            m_displayData.frequency = m_options.frequency;
            m_displayData.showStats = m_options.showStats;
            m_displayData.IQSampleRate = m_options.sampleRate;
            m_displayData.audioSampleRate = m_isStarted ? m_audioFormat.sampleRate : 0;

            if (m_displayData.showStats) {
                m_displayData.stats = m_stats.snapshot();
                {
                    std::lock_guard lock(m_IQMutex);
                    m_displayData.IQQueueDepth = m_IQQueue.size();
                }
                {
                    std::lock_guard lock(m_audioMutex);
                    m_displayData.audioQueueDepth = m_audioQueue.size();
                }
            }
            m_ui.render(m_displayData);

            nextRefresh = now + std::chrono::seconds(1);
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

    stop();
    if (m_workerError) {
        std::rethrow_exception(m_workerError);
    }
}

void LiveSession::setStatusMessage(std::string message) {
    m_displayData.statusMessage = std::move(message);
}

void LiveSession::printToLive(std::string message) {
    setStatusMessage(std::move(message));
    m_ui.render(m_displayData);
}
