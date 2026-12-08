#include "app/commands.hpp"
#include "app/decoder_factory.hpp"
#include "app/live_stats.hpp"
#include "app/live_ui.hpp"

#include "sdr/audio_output.hpp"
#include "sdr/rtl_sdr_source.hpp"

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <exception>
#include <iomanip>
#include <iostream>
#include <memory>
#include <mutex>
#include <span>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <exception>
#include <iostream>
#include <memory>
#include <mutex>
#include <poll.h>
#include <span>
#include <stdexcept>
#include <stop_token>
#include <thread>
#include <utility>
#include <vector>

/* LiveSession holds buffer parameters, thread control variables and holds threading architecture */
class LiveSession {
 public:
    explicit LiveSession(const ProgramOptions& options);
    void run();

 private:
    /* Worker methods assigned to application threads */
    void captureLoop();
    void decodeLoop();
    void audioLoop();

    void commandLoop(LiveUI& ui);
    void requestStop();

    void reportWorkerFailure();
    std::size_t readIQBlock(std::span<std::uint8_t> buffer);
    std::vector<float> decodeIQBlock(const std::span<const std::uint8_t> buffer);

    void enqueueIQBlock(std::vector<std::uint8_t> IQBlock);
    bool dequeueIQBlock(std::vector<std::uint8_t>& IQBlock);
    void enqueueAudioBlock(std::vector<float> audio);

 private:
    static constexpr std::size_t bytesPerSample = 2;
    static constexpr std::size_t samplesPerBlock = 16384;
    static constexpr std::size_t bytesPerBlock = samplesPerBlock * bytesPerSample;

    /* Queue parameters */
    static constexpr std::size_t maxIQBlocks = 32;
    static constexpr std::size_t initialAudioBlocks = 3;
    static constexpr std::size_t maxAudioBlocks = 16;

    static constexpr int inputPollTimeoutMs = 100;

    /* SDR acquisition and DSP */
    RtlSdrSource m_source;
    std::unique_ptr<RadioDecoder> m_decoder;

    /* Audio output */
    AudioFormat m_audioFormat;
    AudioOutput m_audioOutput;

    /* IQ Queue*/
    std::mutex m_IQMutex;
    std::condition_variable m_IQReady;
    std::deque<std::vector<std::uint8_t>> m_IQQueue;

    // Audio queue
    std::mutex m_audioMutex;
    std::condition_variable m_audioReady;
    std::deque<std::vector<float>> m_audioQueue;

    // Thread control
    std::atomic<bool> m_stopping{false};
    std::atomic<bool> m_captureFailed{false};
    std::atomic<bool> m_audioFailed{false};

    // Performance stats
    LiveDisplayData m_displayData;
    std::mutex m_errorMutex;
    std::exception_ptr m_workerError;
    LiveStats m_stats;
};

/* LiveSession implementation*/
LiveSession::LiveSession(const ProgramOptions& options)
    : m_source(
          options.sampleRate, static_cast<std::uint32_t>(options.frequency), options.deviceIndex),
      m_decoder(createDecoder(options)),
      m_audioFormat(m_decoder->audioFormat()),
      m_audioOutput(m_audioFormat.sampleRate, m_audioFormat.channels) {

    /* Fixed values, will be updated live in the future */
    m_displayData.frequency = options.frequency;
    m_displayData.IQSampleRate = static_cast<std::uint32_t>(options.sampleRate);
    m_displayData.audioSampleRate = static_cast<std::uint32_t>(m_audioFormat.sampleRate);
}

/* Start threads and run acquisition and demodulation loop*/
void LiveSession::run() {
    {
        std::cout << "Starting live reception..." << std::endl;

        std::jthread captureThread;
        std::jthread decodeThread;
        std::jthread audioThread;


        try {
            LiveUI ui;

            captureThread = std::jthread(&LiveSession::captureLoop, this);
            decodeThread = std::jthread(&LiveSession::decodeLoop, this);
            audioThread = std::jthread(&LiveSession::audioLoop, this);

            commandLoop(ui);
        } catch (...) {
            requestStop();
            throw;
        }

        requestStop();
    }

    // All worker threads have been joined here.
    // The ncurses terminal has also been restored.

    if (m_workerError) {
        std::rethrow_exception(m_workerError);
    }
}

/* === Worker methods implementation === */
void LiveSession::captureLoop() {
    try {
        while (!m_stopping.load()) {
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

            m_audioOutput.write(audio);
        }
    } catch (const std::exception& error) {
        reportWorkerFailure();
    }
}

/* Main thread wasiting for user input */
void LiveSession::commandLoop(LiveUI& ui) {
    auto nextRefresh = std::chrono::steady_clock::now();

    while (!m_stopping.load()) {
        const auto now = std::chrono::steady_clock::now();

        if (now >= nextRefresh) {
            m_displayData.stats = m_stats.snapshot();

            {
                std::lock_guard lock(m_IQMutex);
                m_displayData.IQQueueDepth = m_IQQueue.size();
            }

            {
                std::lock_guard lock(m_audioMutex);
                m_displayData.audioQueueDepth = m_audioQueue.size();
            }

            ui.render(m_displayData);

            nextRefresh = now + std::chrono::seconds(1);
        }

        const auto command = ui.readCommand();

        if (command && (*command == "q" || *command == "Q" || *command == "quit")) {
            requestStop();
        }
    }
}


/* Read IQ block to the buffer and update the stats object with read time */
std::size_t LiveSession::readIQBlock(std::span<std::uint8_t> buffer) {
    const auto start = std::chrono::steady_clock::now();

    const std::size_t bytesRead = m_source.read(buffer);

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


/* Entry point for live operation */
void runLive(const ProgramOptions& options) {
    LiveSession session(options);
    session.run();
}