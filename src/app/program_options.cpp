#include "app/program_options.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace {
constexpr std::array<std::string_view, 9> commandNames {
    "frequency",
    "sampleRate",
    "mode",
    "stats",
    "input",
    "output",
    "seconds",
    "standard",
    "logfile",
};
}

void printHelp() {
    std::cout << "Usage: rfknife [<command> [options]]\n"
                 "Run rfknife without arguments to open the interactive receiver.\n"
                 "\n"
                 "Commands:\n"
                 "    live                  Start live reception with an RTL-SDR device\n"
                 "    play                  Demodulate and play recorded CU8 IQ samples\n"
                 "    record                Record IQ samples to a CU8 file\n"
                 "    help, --help, -h      Show this help message\n"
                 "\n"
                 "Options:\n"
                 "    --frequency <Hz>      Center frequency for live reception or recording\n"
                 "    --sampleRate <Hz>     IQ sample rate (default: 240 kSps)\n"
                 "    --seconds <seconds>   Recording duration (default: 1)\n"
                 "    --input <file>        Input CU8 IQ file (required for play)\n"
                 "    --output <file>       Output CU8 IQ file (required for record)\n"
                 "    --standard <fm|dab>   Radio standard (default: fm)\n"
                 "    --stats <on|off>      Show performance statistics in the live UI\n"
                 "    --logfile <file>      Append live receiver diagnostics to a file\n"
                 "\n"
                 "Examples:\n"
                 "    rfknife live --frequency 88.1e6\n"
                 "    rfknife record --frequency 100000000 --seconds 10 --output recording.cu8\n"
                 "    rfknife play --input recording.cu8 --standard fm\n";
}


ProgramOptions parseCLIArguments(int argc, char* argv[]) {
    if (argc < 2) {
        throw std::runtime_error("Usage: rfknife <command> [options]");
    }

    ProgramOptions options;

    const std::string_view command = argv[1];

    if (command == "live") {
        options.mode = Mode::Live;
    } else if (command == "play") {
        options.mode = Mode::Play;
    } else if (command == "record") {
        options.mode = Mode::Record;
    } else {
        throw std::runtime_error("Unknown command: " + std::string(command));
    }

    // Commands are in name-value pairs
    for (int i = 2; i < argc; ++i) {
        const std::string_view argument = argv[i++];

        if (i < argc && argument.starts_with("--")) {
            NameValuePair pair;
            pair.name = argument.substr(2);
            pair.value = argv[i];

            applyOption(options, pair);
        } else {
            throw std::runtime_error("Command parsing failed, use rfknife --help for usage");
        }
    }

    return options;
}

/* Parse a double from a string and throw message on fail */
double parseNumericValue(std::string_view value) {
    std::size_t parsedLength = 0;
    try {
        const double number = std::stod(std::string(value), &parsedLength);
        if (parsedLength == value.size() && std::isfinite(number)) {
            return number;
        }
    } catch (const std::logic_error&) {
        // std::stod uses different exceptions for malformed input and overflow.
    }
    throw std::runtime_error("Invalid numerical value: " + std::string(value));
}

/* Parse a "on", or "off" from a string and throw message on fail */
bool parseOnOff(std::string_view value) {
    bool returnValue;
    if (value == "on" || value == "off") {
        returnValue = 1 ? value == "on" : 0;
        return returnValue;
    } else {
        throw std::runtime_error("Invalid value "+std::string(value)+", accepted values are on/off");
    }
}

/* Validate option and update the setting */
void applyOption(ProgramOptions& options, NameValuePair pair) {
    /* Check if the command is registered */
    auto name = pair.name;
    auto value = pair.value;

    if (std::ranges::find(commandNames, name) == commandNames.end()) {
        throw std::runtime_error("Unknown option: " + std::string(name));
    }

    if (name == "frequency" || name == "sampleRate") {
        const double number = parseNumericValue(value);
        if (number < 0.0 || number > std::numeric_limits<std::uint32_t>::max()) {
            throw std::runtime_error("Value out of range for " + std::string(name) + ": " +
                                     std::string(value));
        }
        if (name == "frequency") {
            options.frequency = number;
        } else {
            options.sampleRate = static_cast<std::uint32_t>(number);
        }
    } else if (name == "seconds") {
        options.seconds = parseNumericValue(value);
    } else if (name == "input") {
        options.inputFilename = value;
    } else if (name == "stats") {
        if (value == "reset") {
            options.resetStats = true;
        } else {
            options.showStats = parseOnOff(value);
        }
    } else if (name == "output") {
        options.outputFilename = value;
    } else if (name == "logfile") {
        options.logFilename = value;
    } else if (name == "standard") {
        if (value == "fm") {
            options.standard = RadioStandard::FM;
        } else if (value == "dab") {
            options.standard = RadioStandard::DAB;
        } else {
            throw std::runtime_error("Unknown radio standard: " + std::string(value));
        }
    } else if (name == "mode") {
        if (value == "live") {
            options.mode = Mode::Live;
        } else if (value == "play") {
            options.mode = Mode::Play;
        } else if (value == "record") {
            options.mode = Mode::Record;
        }
    } else {
        throw std::runtime_error("No handler for option: " + std::string(name));
    }
}
