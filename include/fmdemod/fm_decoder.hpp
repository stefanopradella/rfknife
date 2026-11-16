#pragma once

#include "radio/radio_decoder.hpp"

#include "fmdemod/dc_blocker.hpp"
#include "fmdemod/de_emphasis_filter.hpp"
#include "fmdemod/decimator.hpp"
#include "fmdemod/fir_filter.hpp"
#include "fmdemod/fm_demodulator.hpp"

class FMDecoder : public RadioDecoder {
 public:
    FMDecoder();

    AudioFormat audioFormat() const override;

    std::vector<float> process(const std::span<const std::uint8_t> raw) override;

 private:
    FMDemodulator demodulator_;
    DCBlocker dcBlocker_;
    FIRFilter firFilter_;
    Decimator decimator_;
    DeEmphasisFilter deEmphasis_;
};
