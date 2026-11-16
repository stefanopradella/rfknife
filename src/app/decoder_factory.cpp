#include "app/decoder_factory.hpp"

#include "fmdemod/fm_decoder.hpp"

#include <memory>
#include <stdexcept>

std::unique_ptr<RadioDecoder> createDecoder(const ProgramOptions& options) {
    switch (options.standard) {
    case RadioStandard::FM:
        if (options.sampleRate != 240000) {
            throw std::runtime_error("FM decoder requires a 240000 Hz IQ sample rate");
        }

        return std::make_unique<FMDecoder>();

    case RadioStandard::DAB:
        throw std::runtime_error("DAB decoder is not implemented yet");
    }

    throw std::runtime_error("Unknown radio standard");
}

