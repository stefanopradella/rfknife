#include "app/live_session.hpp"

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <mutex>
#include <optional>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

void LiveSession::captureLoop() {
    try {
        while (!m_stopping.load()) {
            /* Read pending requests and set internal varible if change has been requested */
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
