#pragma once

#include "app/live_stats.hpp"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>

struct LiveDisplayData {
    double frequency = 0.0;
    std::uint32_t IQSampleRate = 0;
    std::uint32_t audioSampleRate = 0;

    LiveStatsSnapshot stats;
    std::size_t IQQueueDepth = 0;
    std::size_t audioQueueDepth = 0;
};

class LiveUI {
 public:
    LiveUI();
    ~LiveUI();

    LiveUI(const LiveUI&) = delete;
    LiveUI& operator=(const LiveUI&) = delete;

    void render(const LiveDisplayData& data);
    std::optional<std::string> readCommand();
    int readKey();

 private:
    void renderCommandLine();

    static constexpr int minimumRows = 25;
    static constexpr int minimumColumns = 55;
    static constexpr std::size_t maxCommandLength = 256;

    std::string m_commandLine;
};