#include "app/program_options.hpp"

#include <iostream>
#include <stdexcept>

void printHelp() {
    std::cout << "Usage: rfknife <command> [options]\n"
                 "\n"
                 "Commands:\n"
                 "    live                  Deodulate live RF signal with the selected device (default: rtl-sdr)\n"
                 "    play                  Demodulate and play recorded CU8 IQ samples\n"
                 "    record                Record IQ samples to a CU8 file\n"
                 "    help, --help, -h      Show this help message\n"
                 "\n"
                 "Options:\n"
                 "    --frequency <Hz>      Center frequency for recording (default: 100 MHz)\n"
                 "    --sampleRate <Hz>     IQ sample rate (default: 240 kSps)\n"
                 "    --seconds <seconds>   Recording duration (default: 1)\n"
                 "    --input <file>        Input CU8 IQ file (required for play)\n"
                 "    --output <file>       Output CU8 IQ file (required for record)\n"
                 "    --standard <fm|dab>   Radio standard (default: fm)\n"
                 "\n"
                 "Examples:\n"
                 "    rfknife record --frequency 100000000 --seconds 10 --output recording.cu8\n"
                 "    rfknife play --input recording.cu8 --standard fm\n";
}

ProgramOptions parseArguments(int argc, char* argv[]) {
    if (argc < 2) {
        throw std::runtime_error("Usage: rfknife <command> [options]");
    }

    ProgramOptions options;

    const std::string_view command = argv[1];

    if (command == "live") {
        options.command = Command::Live;
    } else if (command == "play") {
        options.command = Command::Play;
    } else if (command == "record") {
        options.command = Command::Record;
    } else if (command == "help" || command == "--help" || command == "-h") {
        printHelp();
    } else {
        throw std::runtime_error("Unknown command: " + std::string(command));
    }

    for (int i = 2; i < argc; ++i) {
        const std::string_view argument = argv[i];

        if (argument == "--frequency") {
            if (++i >= argc) {
                throw std::runtime_error("Missing value for --frequency");
            }

            options.frequency = std::stod(argv[i]);
        } else if (argument == "--sampleRate") {
            if (++i >= argc) {
                throw std::runtime_error("Missing value for --sampleRate");
            }

            options.sampleRate = std::stod(argv[i]);
        } else if (argument == "--seconds") {
            if (++i >= argc) {
                throw std::runtime_error("Missing value for --seconds");
            }

            options.seconds = std::stod(argv[i]);
        } else if (argument == "--input") {
            if (++i >= argc) {
                throw std::runtime_error("Missing value for --input");
            }

            options.inputFilename = argv[i];
        } else if (argument == "--output") {
            if (++i >= argc) {
                throw std::runtime_error("Missing value for --output");
            }

            options.outputFilename = argv[i];
        } else if (argument == "--standard") {
            if (++i >= argc) {
                throw std::runtime_error("Missing value for --standard");
            }

            const std::string_view value = argv[i];

            if (value == "fm") {
                options.standard = RadioStandard::FM;
            } else if (value == "dab") {
                options.standard = RadioStandard::DAB;
            } else {
                throw std::runtime_error("Unknown radio standard: " + std::string(value));
            }
        } else {
            throw std::runtime_error("Unknown option: " + std::string(argument));
        }
    }

    return options;
}
