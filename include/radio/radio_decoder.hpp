#pragma once

#include <cstdint>
#include <span>
#include <vector>

struct AudioFormat {
    std::uint32_t sampleRate;
    int channels;
};

class RadioDecoder {
 public:
    virtual ~RadioDecoder() = default;

    virtual AudioFormat audioFormat() const = 0;

    virtual std::vector<float> process(const std::span<const std::uint8_t> raw) = 0;
};