#pragma once

#include <complex>
#include <cstdint>
#include <span>
#include <vector>

std::vector<std::complex<float>> convertRawToIQ(const std::span<const std::uint8_t> raw);
