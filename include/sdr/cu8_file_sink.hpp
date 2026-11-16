#pragma once

#include "sdr/iq_sink.hpp"

#include <fstream>
#include <string>

class Cu8FileSink : public IQSink {
 public:
    explicit Cu8FileSink(const std::string& filename);

    void write(std::span<const std::uint8_t> buffer) override;

 private:
    std::ofstream file_;
};
