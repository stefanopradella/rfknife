#pragma once

#include "app/live_stats.hpp"
#include "app/live_ui.hpp"
#include "app/program_options.hpp"
#include "radio/radio_decoder.hpp"
#include "sdr/audio_output.hpp"
#include "sdr/rtl_sdr_source.hpp"

#include <atomic>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <exception>
#include <memory>
#include <mutex>
#include <optional>
#include <span>
#include <string>
#include <thread>
#include <vector>

/* Declare class to avoid includeing all the app_session header for jst this declaration */
class AppSession;

/* Handle the command given by the user. Return 1 if we want to quit the program, otherwise handle
 * the instruction and return 0.
 * CommandResult contains both the exit selection and the command response if any */
struct CommandResult {
    bool exitProgram;
    std::optional<std::string> response;
};

/* LiveSession holds buffer parameters, thread control variables and holds threading architecture */
class LiveSession {
 public:
    LiveSession(AppSession& appSession,
                ProgramOptions& options,
                std::jthread& captureThread,
                std::optional<RtlSdrSource>& source);
    ~LiveSession();
    void run();
    void start();
    void stop();
    void setStatusMessage(std::string message);
    void printToLive(std::string message);

 private:
    /* Worker methods assigned to application threads */
    void captureLoop();
    void decodeLoop();
    void audioLoop();

    CommandResult dispatchCommand(const std::optional<std::string>& command);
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

    /* Thread and session objects*/
    AppSession& m_appSession;
    LiveUI m_ui;
    LiveDisplayData m_displayData;
    ProgramOptions& m_options;

    std::jthread& m_captureThread;
    std::jthread m_decodeThread;
    std::jthread m_audioThread;
    std::optional<RtlSdrSource>& m_source;

    bool m_isStarted = false;

    /* Parameter update objects */
    std::optional<std::uint32_t> m_pendingFrequency;

    /* SDR acquisition and DSP */
    std::unique_ptr<RadioDecoder> m_decoder;

    /* Audio output */
    AudioFormat m_audioFormat;
    std::optional<AudioOutput> m_audioOutput;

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
    std::mutex m_errorMutex;
    std::exception_ptr m_workerError;
    LiveStats m_stats;
};
