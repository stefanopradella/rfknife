#pragma once

#include <cstdint>
#include <span>

class IQSink {
 public:
    virtual ~IQSink() = default;

    virtual void write(std::span<const std::uint8_t> buffer) = 0;
};
