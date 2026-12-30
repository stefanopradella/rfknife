#include "app/app_session.hpp"

#include "sdr/cu8_file_sink.hpp"

#include <algorithm>
#include <cstddef>
#include <span>
#include <sstream>
#include <stdexcept>
#include <vector>

/* Start a batch recording with provided options */
void AppSession::recordBatch() {
    startRecording();

    {
        std::ostringstream message;
        message << "Started recording " << m_options.seconds << " s @ " << m_options.sampleRate / 1e6
                << " MSps, freq: " << m_options.frequency / 1e6 << " MHz...";
        print(message.str());
    }

    waitForRecording();

    {
        std::ostringstream message;
        message << "Recorded IQ samples to " << m_options.outputFilename;
        print(message.str());
    }
}

void AppSession::startRecording() {
    if (m_options.outputFilename.empty()) {
        throw std::runtime_error("Output not set, required for record mode");
    }

    const std::uint64_t targetSamples =
        static_cast<std::uint64_t>(m_options.seconds * static_cast<double>(m_options.sampleRate));

    if (!m_source) {
        m_source.emplace(
            m_options.sampleRate,
            static_cast<std::uint32_t>(m_options.frequency),
            m_options.deviceIndex);
    }

    try {
        m_workerError = nullptr;
        m_captureThread = std::jthread(&AppSession::recordLoop, this, targetSamples);
    } catch (...) {
        m_source.reset();
        throw;
    }
}

void AppSession::waitForRecording() {
    m_captureThread.join();
    m_source.reset();

    rethrowWorkerError();
}

/* Worker code: read files from source and dump to file sink */
void AppSession::recordLoop(std::uint64_t targetSamples) {
    constexpr std::size_t bytesPerSample = 2;
    constexpr std::size_t samplesPerBlock = 16384;
    constexpr std::size_t bytesPerBlock = samplesPerBlock * bytesPerSample;
    const std::uint64_t targetBytes = targetSamples * bytesPerSample;

    try {
        Cu8FileSink sink(m_options.outputFilename);

        std::vector<std::uint8_t> buffer(bytesPerBlock);

        std::uint64_t bytesRecorded = 0;
        while (bytesRecorded < targetBytes) {
            const std::size_t bytesRead = m_source->read(buffer);

            if (bytesRead == 0) {
                throw std::runtime_error("RTL-SDR returned no data");
            }

            const std::size_t validBytes = bytesRead - (bytesRead % bytesPerSample);
            const std::uint64_t remainingBytes = targetBytes - bytesRecorded;

            const std::size_t bytesToWrite =
                static_cast<std::size_t>(std::min<std::uint64_t>(validBytes, remainingBytes));

            sink.write(std::span<const std::uint8_t>(buffer).first(bytesToWrite));

            bytesRecorded += bytesToWrite;
        }
    } catch (...) {
        m_workerError = std::current_exception();
    }
}
