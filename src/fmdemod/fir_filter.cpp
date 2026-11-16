#include "fmdemod/fir_filter.hpp"

FIRFilter::FIRFilter(std::span<const float> coefficients)
    : coefficients_(
          coefficients.begin(),
          coefficients.end()),
      history_(coefficients.size() - 1, 0.0f)
{
}

std::vector<float> FIRFilter::process(const std::vector<float>& input) {
    std::vector<float> extended;
    extended.reserve(history_.size() + input.size());

    extended.insert(
        extended.end(),
        history_.begin(),
        history_.end()
    );

    extended.insert(
        extended.end(),
        input.begin(),
        input.end()
    );

    std::vector<float> output(input.size());

    for (std::size_t n = 0; n < input.size(); ++n) {

        float accumulator = 0.0f;

        const std::size_t current =
            n + history_.size();

        for (std::size_t k = 0; k < coefficients_.size(); ++k) {
            accumulator +=
                coefficients_[k]
                * extended[current - k];
        }

        output[n] = accumulator;
    }

    const std::size_t historySize =
        history_.size();

    for (std::size_t i = 0; i < historySize; ++i) {
        history_[i] =
            extended[extended.size() - historySize + i];
    }

    return output;
}
