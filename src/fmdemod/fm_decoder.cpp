#include "fmdemod/fm_decoder.hpp"

#include "fmdemod/filter_coeffs.hpp"
#include "fmdemod/iq_converter.hpp"

FMDecoder::FMDecoder()
    : dcBlocker_(240000.0f, 5.0f),
      firFilter_(coeffs),
      decimator_(5),
      deEmphasis_(48000.0f, 50e-6f) {
}

AudioFormat FMDecoder::audioFormat() const {
    return {48000, 1};
}

std::vector<float> FMDecoder::process(const std::span<const std::uint8_t> raw) {
    auto iq				= convertRawToIQ(raw);
    auto demodulated	= demodulator_.process(iq);
    auto dcRemoved		= dcBlocker_.process(demodulated);
    auto filtered		= firFilter_.process(dcRemoved);
    auto audio			= decimator_.process(filtered);

    return deEmphasis_.process(audio);
}

