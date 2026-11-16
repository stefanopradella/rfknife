#pragma once

#include <vector>

class DeEmphasisFilter
{
public:
    DeEmphasisFilter(float sampleRate, float tau);

    std::vector<float>
    process(const std::vector<float>& input);

private:
    float alpha_;
    float previousOutput_ = 0.0f;
};
