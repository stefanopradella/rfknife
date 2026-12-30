#pragma once

#include "app/live_stats.hpp"
#include "app/program_options.hpp"
#include "radio/radio_decoder.hpp"
#include "sdr/audio_output.hpp"
#include "sdr/rtl_sdr_source.hpp"
#include "sdr/iq_file_source.hpp"

#include <atomic>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <exception>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <span>
#include <string>
#include <thread>
#include <vector>

struct LiveDisplayData;

class AppSession {
 public:
    explicit AppSession(const ProgramOptions& options);
    void runLive(bool autostart);
    void startLive();
    void stopLive();
    bool liveStarted() const;
    void requestRetune(std::uint32_t frequency);
    void updateLiveDisplay(LiveDisplayData& display);
    void rethrowWorkerError();
    bool hasWorkerError();
    void print(std::string message);
    void resetliveStats();

    /* Recording methods, in app_session_record */
    void recordBatch();
    void startRecording();
    void waitForRecording();

    /* Play methods, in app_session_play */
    void playBatch();
    void startPlay();
    void waitForPlay();
    void fileIQProducerLoop();
    void cleanupPlay();

 private:
    void recordLoop(std::uint64_t targetSamples);
    static void printToStdout(std::string message);

    /* Worker methods assigned to application threads */
    void captureLoop();
    void decodeLoop();
    void audioLoop();

    /* Worker methods helpers */
    void requestStop();
    void reportWorkerFailure();

    /* Audio and IQ queue handling */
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

    ProgramOptions m_options;

    /* TODO see if they can be unified */
    std::optional<RtlSdrSource> m_source;
    std::optional<IQFileSource> m_fileSource;

    std::exception_ptr m_workerError = nullptr;
    std::mutex m_errorMutex;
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
    std::condition_variable m_IQSpaceAvailable;

    /* Audio queue */
    std::mutex m_audioMutex;
    std::condition_variable m_audioReady;
    std::deque<std::vector<float>> m_audioQueue;
    std::condition_variable m_audioSpaceAvailable;

    /* Thread control */
    std::atomic<bool> m_stopping{false};
    std::atomic<bool> m_captureFailed{false};
    std::atomic<bool> m_audioFailed{false};
    bool m_inputFinished = false;
    bool m_decodeFinished = false;

    /* Performance stats */
    LiveStats m_stats;

    /* Thread handles follow the state used by the workers. */
    std::jthread m_captureThread;
    std::jthread m_decodeThread;
    std::jthread m_audioThread;

    std::function<void(std::string)> m_printHandler = printToStdout;
};
