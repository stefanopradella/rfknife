#include "app/commands.hpp"
#include "app/program_options.hpp"
#include "app/run_live.hpp"
#include "app/stderr_redirect.hpp"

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

        const ProgramOptions options = argc > 1 ? parseArguments(argc, argv) : ProgramOptions{};
        switch (options.mode) {
        case Mode::Live: {
            /* Redirect stderr to either /dev/null or logfile since rtlsdr and alsa are spamming the
             * command window with warnings */
            StderrRedirect redirect(options.logFilename);
            LiveSession liveSession(options);
            if (argc > 1) {
                liveSession.start();
            }
            liveSession.run();
            break;
        }
        case Mode::Play:
            runPlay(options);
            break;
        case Mode::Record:
            runRecord(options);
            break;
        }
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }

    return 0;
}
