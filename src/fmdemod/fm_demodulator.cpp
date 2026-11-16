#include "fmdemod/fm_demodulator.hpp"

#include <complex>

std::vector<float> FMDemodulator::process(const std::vector<std::complex<float>>& iq) {
	std::vector<float> output;

	output.reserve(iq.size() - 1);

	for (const auto& sample : iq){
		if (hasPreviousSample_) {
			const auto phaseDifference = sample * std::conj(previousSample_);
			output.emplace_back(std::arg(phaseDifference));
		}
		previousSample_ = sample;
		hasPreviousSample_ = true;
	}

	return output;
}
