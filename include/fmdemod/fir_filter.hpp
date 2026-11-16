#pragma once

#include <span>
#include <vector>

class FIRFilter
{
public:
    explicit FIRFilter(std::span<const float> coefficients);

    std::vector<float> process(const std::vector<float>& input);

private:
    std::vector<float> coefficients_;
    std::vector<float> history_;
};
