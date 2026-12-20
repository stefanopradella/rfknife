#include "app/run_live.hpp"

#include "app/decoder_factory.hpp"

#include <chrono>
#include <exception>
#include <mutex>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>

/* LiveSession implementation*/
LiveSession::LiveSession(const ProgramOptions& options)
    : m_options(options) {}

LiveSession::~LiveSession() {
    if (m_isStarted) {
        stop();
    }
}

CommandResult LiveSession::dispatchCommand(const std::optional<std::string>& command) {
    if (!command) {
        return {false, std::nullopt};
    }

    m_ui.commandHistory.push(*command);

    try {
        std::istringstream input(*command);
        std::string name;
        if (!(input >> name)) {
            return {false, std::nullopt};
        }

        std::string value;
        std::string extra;
        input >> value;
        if (input >> extra) {
            return {false, "Unexpected argument for " + name + ": " + extra};
        }

        if (name == "live") {
            if (!value.empty() && value != "start" && value != "stop") {
                return {false, "Use live start or live stop"};
            }
            name = value.empty() ? "start" : value;
            value.clear();
        }

        if (value.empty()) {
            if (name == "q" || name == "Q" || name == "quit") {
                return {true, std::nullopt};
            }
            if (name == "stop") {
                stop();
                return {false, std::nullopt};
            }
            if (name == "start") {
                if (m_isStarted) {
                    return {false, "Receiver already started, type stop before starting again"};
                }
                start();
                return {false, ""};
            }
            return {false, "Empty argument for " + name};
        }

        applyOption(m_options, name, value);
        
        if (m_isStarted && name == "frequency") {
            std::lock_guard lock(m_IQMutex);
            m_pendingFrequency = static_cast<std::uint32_t>(m_options.frequency);
        }

    } catch (const std::exception& error) {
        return {false, error.what()};
    }
    return {false, ""};
}

/* Start the SDR device and audio thread */
void LiveSession::start() {
    try {
        /* Initialize live session objects */
        m_decoder = createDecoder(m_options);
        m_audioFormat = m_decoder->audioFormat();

        m_source.emplace(
            m_options.sampleRate,
            static_cast<std::uint32_t>(m_options.frequency),
            m_options.deviceIndex);
        m_audioOutput.emplace(m_audioFormat.sampleRate, m_audioFormat.channels);

        /* Start the threads */
        m_stopping = false;
        m_decodeThread = std::jthread(&LiveSession::decodeLoop, this);
        m_audioThread = std::jthread(&LiveSession::audioLoop, this);
        m_captureThread = std::jthread(&LiveSession::captureLoop, this);

        m_isStarted = true;
    } catch (...) {
        stop();
        throw;
    }
}

/* Notify thread stop, wait for join and reset queue and device members */
void LiveSession::stop() {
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

/* Run live command loop */
void LiveSession::run() {
    LiveDisplayData displayData;
    auto nextRefresh = std::chrono::steady_clock::now();

    while (true) {
        const auto now = std::chrono::steady_clock::now();

        if (now >= nextRefresh) {
            displayData.frequency = m_options.frequency;
            displayData.showStats = m_options.showStats;
            displayData.IQSampleRate = m_options.sampleRate;
            displayData.audioSampleRate = m_isStarted ? m_audioFormat.sampleRate : 0;

            if (displayData.showStats) {
                displayData.stats = m_stats.snapshot();
                {
                    std::lock_guard lock(m_IQMutex);
                    displayData.IQQueueDepth = m_IQQueue.size();
                }
                {
                    std::lock_guard lock(m_audioMutex);
                    displayData.audioQueueDepth = m_audioQueue.size();
                }
            }
            m_ui.render(displayData);

            nextRefresh = now + std::chrono::seconds(1);
        }

        const auto commandResult = dispatchCommand(m_ui.readCommand());
        if (commandResult.exitProgram) {
            break;
        }

        if (commandResult.response.has_value()) {
            displayData.statusMessage = commandResult.response;

            /* Force screen refresh instead of waiting the full refresh interval */
            nextRefresh = std::chrono::steady_clock::now();
        }
    }

    stop();
    if (m_workerError) {
        std::rethrow_exception(m_workerError);
    }
}

/* === Worker methods implementation === */
void LiveSession::captureLoop() {
    try {
        while (!m_stopping.load()) {
            /* Update pending requests */
            std::optional<std::uint32_t> frequency;
            {
                std::lock_guard lock(m_IQMutex);
                frequency = m_pendingFrequency;
                m_pendingFrequency.reset();
            }

            if (frequency) {
                m_source->resetBuffer();
                m_source->setCenterFrequency(*frequency);
                m_source->resetBuffer();

                std::lock_guard lock(m_IQMutex);
                m_IQQueue.clear();
            }

            /* Read IQ data */
            std::vector<std::uint8_t> IQBlock(bytesPerBlock);

            const std::size_t bytesRead = readIQBlock(IQBlock);

            if (bytesRead == 0) {
                throw std::runtime_error("RTL-SDR returned no IQ samples");
            }

            IQBlock.resize(bytesRead);

            enqueueIQBlock(std::move(IQBlock));
        }
    } catch (const std::exception& error) {
        reportWorkerFailure();
    }
}

void LiveSession::decodeLoop() {
    while (true) {
        std::vector<std::uint8_t> IQBlock;

        if (!dequeueIQBlock(IQBlock)) {
            if (m_captureFailed.load()) {
                throw std::runtime_error("SDR acquisition failed");
            }

            if (m_audioFailed.load()) {
                throw std::runtime_error("Audio playback stopped");
            }

            return;
        }

        auto audio = decodeIQBlock(IQBlock);

        if (!audio.empty()) {
            enqueueAudioBlock(std::move(audio));
        }
    }
}

/* Read audio samples from the audio queue and pass them to the audio output */
void LiveSession::audioLoop() {
    bool started = false;

    try {
        while (true) {
            std::vector<float> audio;

            {
                std::unique_lock lock(m_audioMutex);

                const std::size_t requiredBlocks = started ? 1 : initialAudioBlocks;

                while (!m_stopping.load() && m_audioQueue.size() < requiredBlocks) {
                    m_audioReady.wait(lock);
                }

                if (m_stopping.load()) {
                    return;
                }

                started = true;

                audio = std::move(m_audioQueue.front());
                m_audioQueue.pop_front();
            }

            m_audioOutput->write(audio);
        }
    } catch (const std::exception& error) {
        reportWorkerFailure();
    }
}


/* Read IQ block to the buffer and update the stats object with read time */
std::size_t LiveSession::readIQBlock(std::span<std::uint8_t> buffer) {
    const auto start = std::chrono::steady_clock::now();

    const std::size_t bytesRead = m_source->read(buffer);

    const auto end = std::chrono::steady_clock::now();

    m_stats.recordReadTime(end - start);

    if (bytesRead % bytesPerSample != 0) {
        throw std::runtime_error("Incomplete IQ sample");
    }

    return bytesRead;
}

/* Process IQ block and update stats */
std::vector<float> LiveSession::decodeIQBlock(std::span<const std::uint8_t> buffer) {
    const auto start = std::chrono::steady_clock::now();

    auto audio = m_decoder->process(buffer);

    const auto end = std::chrono::steady_clock::now();

    const std::size_t audioFrames = audio.size() / static_cast<std::size_t>(m_audioFormat.channels);

    m_stats.recordDecodeResult(end - start, audioFrames);

    return audio;
}

/* Push IQ samples block to queue */
void LiveSession::enqueueIQBlock(std::vector<std::uint8_t> IQBlock) {
    std::size_t queueDepth;

    {
        std::lock_guard lock(m_IQMutex);

        if (m_stopping.load()) {
            return;
        }

        if (m_IQQueue.size() >= maxIQBlocks) {
            throw std::runtime_error("IQ queue full: decoder cannot keep up");
        }

        m_IQQueue.push_back(std::move(IQBlock));
        queueDepth = m_IQQueue.size();
    }

    m_stats.recordIQQueueDepth(queueDepth);
    m_IQReady.notify_one();
}

bool LiveSession::dequeueIQBlock(std::vector<std::uint8_t>& IQBlock) {
    std::unique_lock lock(m_IQMutex);

    while (m_IQQueue.empty() && !m_stopping.load()) {
        m_IQReady.wait(lock);
    }

    if (m_stopping.load()) {
        return false;
    }

    IQBlock = std::move(m_IQQueue.front());
    m_IQQueue.pop_front();

    return true;
}

/* Push audio block to queue and update statistics */
void LiveSession::enqueueAudioBlock(std::vector<float> audio) {
    bool droppedBlock = false;
    std::size_t queueDepth;

    {
        std::lock_guard lock(m_audioMutex);

        if (m_audioQueue.size() >= maxAudioBlocks) {
            m_audioQueue.pop_front();
            droppedBlock = true;
        }

        m_audioQueue.push_back(std::move(audio));
        queueDepth = m_audioQueue.size();
    }

    m_stats.recordAudioQueueEvent(queueDepth, droppedBlock);

    m_audioReady.notify_one();
}

/* Notify the stop event to everyone. This is called both on demanded stop and on exception */
void LiveSession::requestStop() {
    {
        std::scoped_lock lock(m_IQMutex, m_audioMutex);
        m_stopping = true;
    }

    m_IQReady.notify_all();
    m_audioReady.notify_all();
}

void LiveSession::reportWorkerFailure() {
    {
        std::lock_guard lock(m_errorMutex);

        if (!m_workerError) {
            m_workerError = std::current_exception();
        }
    }

    requestStop();
}
