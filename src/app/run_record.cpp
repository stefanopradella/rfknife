#include "app/commands.hpp"

#include "sdr/cu8_file_sink.hpp"
#include "sdr/rtl_sdr_source.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <span>
#include <stdexcept>
#include <vector>

void runRecord(const ProgramOptions& options) {
    constexpr std::size_t bytesPerSample = 2;
    constexpr std::size_t samplesPerBlock = 16384;
    constexpr std::size_t bytesPerBlock = samplesPerBlock * bytesPerSample;

    if (options.outputFilename.empty()) {
        throw std::runtime_error("--output is required for record mode");
    }

    const auto centerFrequency = static_cast<std::uint32_t>(options.frequency);

    const auto targetSamples =
        static_cast<std::uint64_t>(options.seconds * static_cast<double>(options.sampleRate));

    const std::uint64_t targetBytes = targetSamples * bytesPerSample;

    RtlSdrSource source(options.sampleRate, centerFrequency, options.deviceIndex);

    // TODO Switch on the file extension to select sink
    Cu8FileSink sink(options.outputFilename);

    std::vector<std::uint8_t> buffer(bytesPerBlock);

    if (options.mode != Mode::Live) {
        std::cout << "Started recording " << options.seconds << " s @ " << options.sampleRate / 1e6
                << " MSps, freq: " << centerFrequency / 1e6 << " MHz\n";
    }

    std::uint64_t bytesRecorded = 0;
    while (bytesRecorded < targetBytes) {
        const std::size_t bytesRead = source.read(buffer);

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

    if (options.mode != Mode::Live) {
        std::cout   << "Recorded " << targetSamples << " IQ samples to " << options.outputFilename
                    << '\n';
    }
}
