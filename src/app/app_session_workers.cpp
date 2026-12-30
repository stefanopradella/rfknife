#include "app/app_session.hpp"

#include "app/decoder_factory.hpp"

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <iostream>
#include <cmath>
#include <mutex>
#include <optional>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

void AppSession::captureLoop() {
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

void AppSession::decodeLoop() {
    try {
        while (true) {
            std::vector<std::uint8_t> IQBlock;

            if (!dequeueIQBlock(IQBlock)) {
                if (m_captureFailed.load()) {
                    throw std::runtime_error("SDR acquisition failed");
                }

                if (m_audioFailed.load()) {
                    throw std::runtime_error("Audio playback stopped");
                }

                /* If we got here without errors, it means that queue is just empty because the producer
                * has finished the data. Terminate operation and stop gracefully */
                {
                    std::lock_guard lock(m_audioMutex);
                    m_decodeFinished = true;
                }
                m_audioReady.notify_one();
                return;
            }

            auto audio = decodeIQBlock(IQBlock);

            if (!audio.empty()) {
                enqueueAudioBlock(std::move(audio));
            }
        }
    } catch (...) {
        reportWorkerFailure();
    }
}

/* Read audio samples from the audio queue and pass them to the audio output */
void AppSession::audioLoop() {
    bool started = false;

    try {
        while (true) {
            std::vector<float> audio;

            {
                std::unique_lock lock(m_audioMutex);

                const std::size_t requiredBlocks = started ? 1 : initialAudioBlocks;

                while (!m_stopping.load() && !m_decodeFinished && m_audioQueue.size() < requiredBlocks) {
                    m_audioReady.wait(lock);
                }

                if (m_stopping.load() || m_audioQueue.empty()) {
                    return;
                }

                started = true;

                audio = std::move(m_audioQueue.front());
                m_audioQueue.pop_front();
            }

            m_audioSpaceAvailable.notify_one();

            m_audioOutput->write(audio);
        }
    } catch (const std::exception& error) {
        reportWorkerFailure();
    }
}

/* Read IQ block to the buffer and update the stats object with read time */
std::size_t AppSession::readIQBlock(std::span<std::uint8_t> buffer) {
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
std::vector<float> AppSession::decodeIQBlock(std::span<const std::uint8_t> buffer) {
    const auto start = std::chrono::steady_clock::now();

    auto audio = m_decoder->process(buffer);

    const auto end = std::chrono::steady_clock::now();

    const std::size_t audioFrames = audio.size() / static_cast<std::size_t>(m_audioFormat.channels);

    m_stats.recordDecodeResult(end - start, audioFrames);

    return audio;
}

/* Push IQ samples block to queue */
void AppSession::enqueueIQBlock(std::vector<std::uint8_t> IQBlock) {
    std::size_t queueDepth;

    {
        std::unique_lock lock(m_IQMutex);

        /* Handle the case where IQ queue is full and wait for a slot to free */
        while(!m_stopping.load() && m_IQQueue.size() == maxIQBlocks) {
            m_IQSpaceAvailable.wait(lock);
        }

        if (m_stopping.load()) {
            return;
        }

        m_IQQueue.push_back(std::move(IQBlock));
        queueDepth = m_IQQueue.size();
    }

    m_stats.recordIQQueueDepth(queueDepth);
    m_IQReady.notify_one();
}

bool AppSession::dequeueIQBlock(std::vector<std::uint8_t>& IQBlock) {
    std::unique_lock lock(m_IQMutex);

    while (m_IQQueue.empty() && !m_stopping.load() && !m_inputFinished) {
        m_IQReady.wait(lock);
    }

    if (m_stopping.load() || m_IQQueue.empty()) {
        return false;
    }

    IQBlock = std::move(m_IQQueue.front());
    m_IQQueue.pop_front();

    /* Notify waiting threads that a slot has become free */
    lock.unlock();
    m_IQSpaceAvailable.notify_one();

    return true;
}

/* Push audio block to queue and update statistics */
void AppSession::enqueueAudioBlock(std::vector<float> audio) {
    bool droppedBlock = false;
    std::size_t queueDepth;

    {
        std::unique_lock lock(m_audioMutex);

        if (!m_stopping.load() && m_audioQueue.size() >= maxAudioBlocks) {
            m_audioSpaceAvailable.wait(lock);
        }

        if (m_stopping.load()) {
            return;
        }

        m_audioQueue.push_back(std::move(audio));
        queueDepth = m_audioQueue.size();
    }

    m_stats.recordAudioQueueEvent(queueDepth, droppedBlock);

    m_audioReady.notify_one();
}

/* Notify the stop event to everyone. This is called both on demanded stop and on exception */
void AppSession::requestStop() {
    {
        std::scoped_lock lock(m_IQMutex, m_audioMutex);
        m_stopping = true;
    }

    m_IQReady.notify_all();
    m_audioReady.notify_all();

    /* Notify to the threads that are waiting for space to free, so they can exit */
    m_IQSpaceAvailable.notify_all();
    m_audioSpaceAvailable.notify_all();
}

void AppSession::reportWorkerFailure() {
    {
        std::lock_guard lock(m_errorMutex);

        if (!m_workerError) {
            m_workerError = std::current_exception();
        }
    }

    requestStop();
}

/* Start the SDR device and audio thread */
void AppSession::startLive() {
    try {
        m_isStarted = true;

        m_inputFinished = false;
        m_decodeFinished = false;
        
        /* Initialize live session objects */
        m_decoder = createDecoder(m_options);
        m_audioFormat = m_decoder->audioFormat();

        m_source.emplace(m_options.sampleRate, static_cast<std::uint32_t>(m_options.frequency),
                         m_options.deviceIndex);
        m_audioOutput.emplace(m_audioFormat.sampleRate, m_audioFormat.channels);

        /* Start the threads */
        m_stopping = false;
        m_decodeThread = std::jthread(&AppSession::decodeLoop, this);
        m_audioThread = std::jthread(&AppSession::audioLoop, this);
        m_captureThread = std::jthread(&AppSession::captureLoop, this);
    } catch (...) {
        stopLive();
        throw;
    }
}

/* Notify thread stop, wait for join and reset queue and device members */
void AppSession::stopLive() {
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