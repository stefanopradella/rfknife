#pragma once

#include <vector>

class DCBlocker
{
public:
    DCBlocker(float sampleRate, float cutoffFrequency);

    std::vector<float> process(const std::vector<float>& input);

private:
    float r_;

    float previousInput_ = 0.0f;
    float previousOutput_ = 0.0f;
};
