#include "app/live_stats.hpp"

void LiveStats::recordReadTime(std::chrono::steady_clock::duration duration) {
    std::lock_guard lock(m_mutex);

    m_readSeconds += std::chrono::duration<double>(duration).count();
    ++m_readBlocks;
}

void LiveStats::recordDecodeResult(
    std::chrono::steady_clock::duration duration,
    std::size_t audioFrames
) {
    std::lock_guard lock(m_mutex);

    m_decodeSeconds += std::chrono::duration<double>(duration).count();
    ++m_decodedBlocks;
    m_producedAudioFrames += audioFrames;
}

void LiveStats::recordIQQueueDepth(std::size_t depth) {
    std::lock_guard lock(m_mutex);

    if (depth > m_maxIQQueueDepth) {
        m_maxIQQueueDepth = depth;
    }
}

void LiveStats::recordAudioQueueEvent(std::size_t depth, bool droppedBlock) {
    std::lock_guard lock(m_mutex);

    if (depth > m_maxAudioQueueDepth) {
        m_maxAudioQueueDepth = depth;
    }

    if (droppedBlock) {
        ++m_droppedAudioBlocks;
    }
}

void LiveStats::recordAudioUnderflowCount(std::size_t count) {
    std::lock_guard lock(m_mutex);
    m_audioUnderflows = count;
}

LiveStatsSnapshot LiveStats::snapshot() const {
    std::lock_guard lock(m_mutex);

    return {
        .readSeconds = m_readSeconds,
        .decodeSeconds = m_decodeSeconds,
        .readBlocks = m_readBlocks,
        .decodedBlocks = m_decodedBlocks,
        .producedAudioFrames = m_producedAudioFrames,
        .droppedAudioBlocks = m_droppedAudioBlocks,
        .audioUnderflows = m_audioUnderflows,
        .maxIQQueueDepth = m_maxIQQueueDepth,
        .maxAudioQueueDepth = m_maxAudioQueueDepth
    };
}

void LiveStats::reset(){
    std::lock_guard lock(m_mutex);

    m_readSeconds = 0;
    m_decodeSeconds = 0;
    m_readBlocks = 0;
    m_decodedBlocks = 0;
    m_producedAudioFrames = 0;
    m_droppedAudioBlocks = 0;
    m_audioUnderflows = 0;
    m_maxIQQueueDepth = 0;
    m_maxAudioQueueDepth = 0;
}