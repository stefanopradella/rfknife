#pragma once

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <mutex>

#include "app/program_options.hpp"

/* This structure is returned by the snapshot method of LiveStats */
struct LiveStatsSnapshot {
    double readSeconds                  =   0.0;
    double decodeSeconds                =   0.0;
    
    std::uint64_t readBlocks            =   0;
    std::uint64_t decodedBlocks         =   0;
    std::uint64_t producedAudioFrames   =   0;
    std::uint64_t droppedAudioBlocks    =   0;
    std::uint64_t audioUnderflows       =   0;
    
    std::size_t maxIQQueueDepth         =   0;
    std::size_t maxAudioQueueDepth      =   0;
};

/* Statistics collector */
class LiveStats {
 public:
    void recordReadTime(std::chrono::steady_clock::duration duration);
    void recordDecodeResult(
        std::chrono::steady_clock::duration duration,
        std::size_t audioFrames);
    void recordIQQueueDepth(std::size_t depth);
    void recordAudioQueueEvent(std::size_t depth, bool droppedBlock);
    void recordAudioUnderflowCount(std::size_t count);

    LiveStatsSnapshot snapshot() const;
    void reset();

 private:
    mutable std::mutex m_mutex;
    
    double m_readSeconds                =   0.0;
    double m_decodeSeconds              =   0.0;

    std::uint64_t m_readBlocks          =   0;
    std::uint64_t m_decodedBlocks       =   0;
    std::uint64_t m_producedAudioFrames =   0;
    std::uint64_t m_droppedAudioBlocks  =   0;
    std::uint64_t m_audioUnderflows     =   0;
    
    std::size_t m_maxIQQueueDepth       =   0;
    std::size_t m_maxAudioQueueDepth    =   0;
};
