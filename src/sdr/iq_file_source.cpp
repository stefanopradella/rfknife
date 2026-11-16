#include "sdr/iq_file_source.hpp"

#include <stdexcept>

IQFileSource::IQFileSource(const std::string& filename)
    : file_(filename, std::ios::binary) {
    if (!file_) {
        throw std::runtime_error("Cannot open IQ file: " + filename);
    }
}

std::size_t IQFileSource::read(std::span<std::uint8_t> buffer) {
    file_.read(
        reinterpret_cast<char*>(buffer.data()),
        static_cast<std::streamsize>(buffer.size())
    );

    if (file_.bad()) {
        throw std::runtime_error("Error reading IQ file");
    }

    return static_cast<std::size_t>(file_.gcount());
}

