#include "app/app_session.hpp"
#include "app/commands.hpp"
#include "app/program_options.hpp"

#include <exception>
#include <iostream>
#include <string_view>

int main(int argc, char* argv[]) {
    try {
        const std::string_view command = argc > 1 ? argv[1] : "";
        if (command == "help" || command == "--help" || command == "-h") {
            printHelp();
            return 0;
        }

        const ProgramOptions options = argc > 1 ? parseCLIArguments(argc, argv) : ProgramOptions{};
        AppSession session(options);

        switch (options.mode) {
        case Mode::Live: {
            session.runLive(argc > 1);
            break;
        }
        case Mode::Play:
            session.playBatch();
            break;
        case Mode::Record:
            session.recordBatch();
            break;
        }
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }

    return 0;
}
