#include "fmdemod/fm_decoder.hpp"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <numbers>
#include <span>
#include <vector>

int main() {

    constexpr double refAudioSampleRate = 48e3;
    constexpr double toneDuration = 1; 
    constexpr double refAudioNumSamples = toneDuration * refAudioSampleRate;

    constexpr std::size_t sampleRate = 240000;
    constexpr double toneFrequency = 6e3;
    constexpr double frequencyDeviation = 25e3;
    constexpr std::size_t bytesPerBlock = 2 * 16384;

    std::vector<std::uint8_t> cu8(2 * sampleRate);

    for (std::size_t i = 0; i < (sampleRate*toneDuration); ++i) {
        const double time = static_cast<double>(i) / sampleRate;
        const double phase = (frequencyDeviation / toneFrequency) *
                             std::sin(2.0 * std::numbers::pi * toneFrequency * time);

        /* Write real and imag part to interleaved samples */
        cu8[2 * i]      =   static_cast<std::uint8_t>(std::lround(127.5 * (std::cos(phase) + 1.0)));
        cu8[2 * i + 1]  =   static_cast<std::uint8_t>(std::lround(127.5 * (std::sin(phase) + 1.0)));
    }

    FMDecoder decoder;
    const auto format = decoder.audioFormat();
    assert(format.sampleRate == refAudioSampleRate);
    assert(format.channels == 1);

    const std::span<const std::uint8_t> iqBytes{cu8};
    std::size_t audioSamples = 0;

    for (std::size_t offset = 0; offset < iqBytes.size(); offset += bytesPerBlock) {
        const auto count = std::min(bytesPerBlock, iqBytes.size() - offset);
        audioSamples += decoder.process(iqBytes.subspan(offset, count)).size();
    }

    assert(audioSamples == refAudioNumSamples);
}