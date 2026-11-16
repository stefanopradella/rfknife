#pragma once

#include "app/program_options.hpp"
#include "radio/radio_decoder.hpp"

#include <memory>

std::unique_ptr<RadioDecoder> createDecoder(const ProgramOptions& options);
