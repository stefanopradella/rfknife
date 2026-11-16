#include "sdr/cu8_file_sink.hpp"

#include <stdexcept>

Cu8FileSink::Cu8FileSink(const std::string& filename)
	:file_(filename, std::ios::binary) {
	if (!file_) {
		throw std::runtime_error("Cannot open output file: "+filename);
	}
}

void Cu8FileSink::write(std::span<const std::uint8_t> buffer) {
	file_.write(
		reinterpret_cast<const char*>(buffer.data()),
		static_cast<std::streamsize>(buffer.size())
		);

	if (!file_) {
        throw std::runtime_error("Error writing CU8 output file!");
    }
}
