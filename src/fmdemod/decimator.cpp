#include "fmdemod/decimator.hpp"

Decimator::Decimator(std::size_t factor)
    : factor_(factor)
{
}

std::vector<float> Decimator::process(const std::vector<float>& input) {
    std::vector<float> output;

    output.reserve(input.size() / factor_ + 1);

    for (const float sample : input) {

        if (phase_ == 0) {
            output.emplace_back(sample);
        }

        ++phase_;

        if (phase_ == factor_) {
            phase_ = 0;
        }
    }

    return output;
}
