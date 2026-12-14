#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

enum class Mode {
    Live,
    Play,
    Record
};

enum class RadioStandard {
	FM,
	DAB
};

struct ProgramOptions {
    Mode mode = Mode::Live;
	RadioStandard standard = RadioStandard::FM;

    double frequency = 0.0;
    double seconds = 0.0;

	std::uint32_t sampleRate = 240000;
	std::uint32_t deviceIndex = 0;

    std::string inputFilename;
    std::string outputFilename;

    bool showStats = 0;
    std::optional<std::string> logFilename;
};

void printHelp();
ProgramOptions parseArguments(int argc, char *argv[]);
void applyOption(ProgramOptions& options, std::string_view name, std::string_view value);
