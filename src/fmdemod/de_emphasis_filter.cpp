#include "fmdemod/de_emphasis_filter.hpp"

#include <cmath>

DeEmphasisFilter::DeEmphasisFilter(
    float sampleRate,
    float tau)
{
    alpha_ =
        std::exp(-1.0f / (sampleRate * tau));
}

std::vector<float>
DeEmphasisFilter::process(
    const std::vector<float>& input)
{
    std::vector<float> output(input.size());

    for (std::size_t i = 0; i < input.size(); ++i) {

        const float currentOutput =
            (1.0f - alpha_) * input[i]
            + alpha_ * previousOutput_;

        output[i] = currentOutput;
        previousOutput_ = currentOutput;
    }

    return output;
}
