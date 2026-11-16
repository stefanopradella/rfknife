#include "fmdemod/audio_processing.hpp"

#include <cmath>

std::vector<float> deEmphasis(
    const std::vector<float>& input,
    float sampleRate,
    float tau)
{
    std::vector<float> output(input.size());

    if (input.empty()) {
        return output;
    }

    const float alpha =
        std::exp(-1.0f / (sampleRate * tau));

    float previousOutput = 0.0f;

    for (std::size_t i = 0; i < input.size(); ++i) {

        const float currentOutput =
            (1.0f - alpha) * input[i]
            + alpha * previousOutput;

        output[i] = currentOutput;

        previousOutput = currentOutput;
    }

    return output;
}

std::vector<float> firFilter(const std::vector<float>& input, std::span<const float> coefficients) {
	std::vector<float> output(input.size(), 0.0f);

	for(std::size_t n = 0; n < input.size(); ++n) {
		float accumulator = 0.0f;
		
		for(std::size_t k = 0; k < coefficients.size(); ++k) {
			if(n>=k) {
				accumulator += coefficients[k] * input[n-k];
			}
		}
		output[n] = accumulator;
	}

	return output;
}

std::vector<float> decimate(const std::vector<float>& input, std::size_t factor) {
	std::vector<float> output;

	output.reserve(input.size() / factor);

	for(std::size_t i = 0; i < input.size(); i += factor) {
		output.emplace_back(input[i]);
	}

	return output;
}

void removeDC(std::vector<float>& signal) {

	float mean = 0.0f;

	for(const float sample : signal) {
		mean += sample;
	}
	mean /= static_cast<float>(signal.size());

	for(float& sample : signal) {
		sample -= mean;
	}
	
}


