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

struct NameValuePair {
    std::string_view name;
    std::string_view value;
};

struct ProgramOptions {
    Mode mode = Mode::Live;
	RadioStandard standard = RadioStandard::FM;

    double frequency = 0.0;
    double seconds = 1.0;

	std::uint32_t sampleRate = 240000;
	std::uint32_t deviceIndex = 0;

    std::string inputFilename;
    std::string outputFilename;

    bool showStats = false;
    bool resetStats = false;
    std::optional<std::string> logFilename;
};

void printHelp();
ProgramOptions parseCLIArguments(int argc, char *argv[]);
void applyOption(ProgramOptions& options, NameValuePair pair);
