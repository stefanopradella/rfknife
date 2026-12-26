#pragma once

#include "app/program_options.hpp"
#include "sdr/rtl_sdr_source.hpp"

#include <cstdint>
#include <exception>
#include <functional>
#include <optional>
#include <string>
#include <thread>

class AppSession {
 public:
    explicit AppSession(const ProgramOptions& options);
    void runLive(bool autostart);
    void print(std::string message);

    void recordBatch();
    void startRecording();
    void waitForRecording();

 private:
    void recordLoop(std::uint64_t targetSamples);
    static void printToStdout(std::string message);
 private:
    ProgramOptions m_options;

    std::optional<RtlSdrSource> m_source;

    std::exception_ptr m_workerError = nullptr;
    std::jthread m_captureThread;
    std::function<void(std::string)> m_printHandler = printToStdout;
    };
