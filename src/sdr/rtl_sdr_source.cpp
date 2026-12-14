#include "sdr/rtl_sdr_source.hpp"

#include <stdexcept>
#include <string>

RtlSdrSource::RtlSdrSource(std::uint32_t sampleRate,
                           std::uint32_t centerFrequency,
                           std::uint32_t deviceIndex) {
    if (rtlsdr_open(&device_, deviceIndex) < 0) {
        throw std::runtime_error("Failed to open RTL-SDR device" + std::to_string(deviceIndex));
    }

    try {
        setCenterFrequency(centerFrequency);

        if (rtlsdr_set_sample_rate(device_, sampleRate) < 0) {
            throw std::runtime_error("Failed to set sample rate");
        }

        if (rtlsdr_set_tuner_gain_mode(device_, 0) < 0) {
            throw std::runtime_error("Failed to enable RTL-SDR automatic gain");
        }

        resetBuffer();
    } catch (...) {
        rtlsdr_close(device_);
        device_ = nullptr;
        throw;
    }
}

RtlSdrSource::~RtlSdrSource() {
    if (device_ != nullptr) {
        rtlsdr_close(device_);
    }
}

std::size_t RtlSdrSource::read(std::span<std::uint8_t> buffer) {
    int bytesRead = 0;

    const int result = rtlsdr_read_sync(
		device_, 
		buffer.data(), 
		static_cast<int>(buffer.size()), 
		&bytesRead);

    if (result < 0) {
		throw std::runtime_error("RTL-SDR read failed");
	}

    return static_cast<std::size_t>(bytesRead);
}

/* Set receiver center frequency */
void RtlSdrSource::setCenterFrequency(std::uint32_t frequency) {
    if (rtlsdr_set_center_freq(device_, frequency) < 0) {
        throw std::runtime_error("[RTL-SDR] Failed to set center frequency");
    }
}

/* Reset device buffers. This should be used to avoid errors before and after changing receiver parameters */
void RtlSdrSource::resetBuffer() {
    if (rtlsdr_reset_buffer(device_) < 0) {
        throw std::runtime_error("[RTL-SDR] Failed to reset buffer");
    }
}
