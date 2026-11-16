#include "app/commands.hpp"
#include "app/decoder_factory.hpp"
#include "app/program_options.hpp"

#include "radio/radio_decoder.hpp"

#include "sdr/audio_output.hpp"
#include "sdr/cu8_file_sink.hpp"
#include "sdr/iq_file_source.hpp"
#include "sdr/rtl_sdr_source.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <iostream>
#include <limits>
#include <memory>
#include <span>
#include <stdexcept>
#include <vector>

/* Required for live play*/

#include <atomic>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <stop_token>
#include <thread>
#include <utility>

int main(int argc, char* argv[]) {
    try {
        const ProgramOptions options = parseArguments(argc, argv);

        switch (options.command) {
        case Command::Live:
            runLive(options);
            break;

        case Command::Play:
            // process IQ file
            runPlay(options);
            break;

        case Command::Record:
            // record IQ samples
            runRecord(options);
        }
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }

    return 0;
}
