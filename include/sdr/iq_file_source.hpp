#pragma once

#include "sdr/iq_source.hpp"

#include <cstddef>
#include <cstdint>
#include <fstream>
#include <span>
#include <string>

class IQFileSource : public IQSource {
 public:
    explicit IQFileSource(const std::string& filename);

    std::size_t read(std::span<std::uint8_t> buffer) override;

 private:
    std::ifstream file_;
};

