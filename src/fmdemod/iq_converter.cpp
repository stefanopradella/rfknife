#include "fmdemod/iq_converter.hpp"

#include <cstddef>

std::vector<std::complex<float>> convertRawToIQ(const std::span<const std::uint8_t> raw) {
/* convert unsigned 8-bit samples into complex iq data */	

	std::vector<std::complex<float>> iq;
	iq.reserve(raw.size() / 2);
	
	for(std::size_t i=0; i+1 < raw.size(); i+=2) {
		const float real = (static_cast<float>(raw[i]) - 127.5f) / 127.5f;
		const float imag = (static_cast<float>(raw[i+1]) - 127.5f) / 127.5f;
		
		iq.emplace_back(real, imag);
	}

	return iq;
}