#include "app/commands.hpp"
#include "app/decoder_factory.hpp"

#include "sdr/audio_output.hpp"
#include "sdr/iq_file_source.hpp"

#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <vector>

void runPlay(const ProgramOptions& options) {
    constexpr std::size_t bytesPerSample = 2;
    constexpr std::size_t samplesPerBlock = 16384;
    constexpr std::size_t bytesPerBlock = samplesPerBlock * bytesPerSample;

    if (options.inputFilename.empty()) {
        throw std::runtime_error("--input is required for play mode");
    }

    std::unique_ptr<RadioDecoder> decoder = createDecoder(options);

    IQFileSource source(options.inputFilename);

    const AudioFormat format = decoder->audioFormat();
    AudioOutput audioOutput(format.sampleRate, format.channels);

    std::vector<std::uint8_t> buffer(bytesPerBlock);

    while (true) {
        const std::size_t bytesRead = source.read(buffer);

        if (bytesRead == 0) {
            break;
        }

        if (bytesRead % bytesPerSample != 0) {
            throw std::runtime_error("Invalid CU8 file: incomplete IQ sample");
        }

        buffer.resize(bytesRead);

        auto audio = decoder->process(buffer);

        if (!audio.empty()) {
            audioOutput.write(audio);
        }

        buffer.resize(bytesPerBlock);
    }
}