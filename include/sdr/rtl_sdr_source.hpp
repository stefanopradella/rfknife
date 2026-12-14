#pragma once

#include "sdr/iq_source.hpp"

#include <cstddef>
#include <cstdint>
#include <span>

#include <rtl-sdr.h>

class RtlSdrSource : public IQSource {
 public:
    RtlSdrSource(std::uint32_t sampleRate,
                 std::uint32_t centerFrequency,
                 std::uint32_t deviceIndex = 0);

    ~RtlSdrSource();

    std::size_t read(std::span<std::uint8_t> buffer) override;
    void setCenterFrequency(std::uint32_t frequency);
    void resetBuffer();

 private:
    rtlsdr_dev_t* device_ = nullptr;
};
