#pragma once

#include <cstdint>
#include <string> 

enum class Command {
    Live,
    Play,
    Record
};

enum class RadioStandard {
	FM,
	DAB
};

struct ProgramOptions {
    Command command = Command::Live;
	RadioStandard standard = RadioStandard::FM;

    double frequency = 0.0;
    double seconds = 0.0;

	std::uint32_t sampleRate = 240000;
	std::uint32_t deviceIndex = 0;

    std::string inputFilename;
    std::string outputFilename;
};

ProgramOptions parseArguments(int argc, char *argv[]);
