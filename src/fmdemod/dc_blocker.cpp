#include "fmdemod/dc_blocker.hpp"

#include <cmath>
#include <numbers>

DCBlocker::DCBlocker(float sampleRate, float cutoffFrequency)
{
    r_ = std::exp(
        -2.0f * std::numbers::pi_v<float>
        * cutoffFrequency
        / sampleRate
    );
}

std::vector<float> DCBlocker::process(const std::vector<float>& input) {
    std::vector<float> output(input.size());

    for (std::size_t i = 0; i < input.size(); ++i) {

        const float currentOutput =
            input[i]
            - previousInput_
            + r_ * previousOutput_;

        output[i] = currentOutput;

        previousInput_ = input[i];
        previousOutput_ = currentOutput;
    }

    return output;
}
