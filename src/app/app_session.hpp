#pragma once

#include "app/program_options.hpp"
#include "sdr/rtl_sdr_source.hpp"

#include <atomic>
#include <cstdint>
#include <exception>
#include <optional>
#include <string>
#include <thread>

class AppSession {
 public:
    explicit AppSession(const ProgramOptions& options);
    void runLive(bool autostart);
    void print(std::string message);

    void recordBatch();
    bool recordingFinished() const;
    void startRecording();
    void waitForRecording();

 private:
    void recordLoop(std::uint64_t targetSamples);

 private:
    ProgramOptions m_options;

    std::optional<RtlSdrSource> m_source;

    std::exception_ptr m_workerError = nullptr;

    /* Thread control */
    std::atomic<bool> m_stopping{false};
    std::atomic<bool> m_recordingFinished{false};

    std::jthread m_captureThread;
    };