#pragma once

#include <cstddef>
#include <vector>

class Decimator
{
public:
    explicit Decimator(std::size_t factor);

    std::vector<float> process(const std::vector<float>& input);

private:
    std::size_t factor_;
    std::size_t phase_ = 0;
};
