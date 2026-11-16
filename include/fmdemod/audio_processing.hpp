#pragma once

#include <span>
#include <vector>


std::vector<float> firFilter(const std::vector<float>& input, std::span<const float> coefficients);

std::vector<float> decimate(const std::vector<float>& input, std::size_t factor);


void removeDC(std::vector<float>& signal);

std::vector<float> deEmphasis(const std::vector<float>& input, float sampleRate, float tau);
