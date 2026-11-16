#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

class IQSource {
 public:
    virtual ~IQSource() = default;

    virtual std::size_t read(std::span<std::uint8_t> buffer) = 0;
};
