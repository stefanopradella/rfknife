# rfknife

rfknife is a C++20 SDR receiver for broadcast FM. It can receive live audio 
from an RTL-SDR dongle, record raw IQ samples, and demodulate recordings for playback.

![rfknife receiving FM with live pipeline statistics](docs/images/live-reception.png)

## Build

You need a C++20 compiler, CMake 3.20 or newer, `pkg-config`, and the development
libraries for librtlsdr, PortAudio, and ncurses. On Debian or Ubuntu, install
these packages.

```sh
sudo apt install build-essential cmake pkg-config librtlsdr-dev portaudio19-dev libncurses-dev
```

Run the build commands from the repository root.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

## Basic usage

### Listen to live FM

Connect an RTL-SDR dongle and antenna. Replace `100e6` with the frequency of a
local FM station in Hz.

```sh
./build/rfknife live --frequency 100e6
```

At the receiver prompt, type `frequency 101.5e6` and press Enter to retune. 
Use `stats on` to show performance statistics, `stop` to stop reception, and `quit` to exit. 
Running `./build/rfknife` without arguments opens the same prompt. Set the frequency there and enter `start` when ready.

### Record and replay IQ

From live mode, type `record seconds 10 output station.cu8` to record 10 seconds of received IQ data to the file.
Recording in live mode stops live reception. To resume, enter `start`.
Type `play input station.cu8` to read and demodulate data from the same file. Playback currently expects interleaved 8-bit unsigned I-Q data (CU8) sampled at 240 kS/s.

### Command syntax

When called from CLI, rfknife follows the syntax `rfknife [<command> [--<option> <value>] ...]`.
Available modes are `live`, `record` and `play`.
Record and play modes perform batch recording/playback and then terminate.
Live mode starts the receiver with terminal UI for interactive usage.

#### Live mode commands
In live mode, commands can be supplied in the form `[<action>] [<option> <value>]...`.
If action is present, name-value options are applied before executing the command.
Some examples are:
```
start
stats on
frequency 101.5e6
record seconds 10 output station.cu8
play input station.cu8
start
```

### How it works

`RTL-SDR or CU8 file → IQ queue → FM decoder → audio queue → PortAudio`

The core of the program is composed of three workers:
- Source worker: reads samples from either RTL-SDR or file input
- Decode worker: performs demodulation from 240 kS/s IQ data to 48 kHz mono audio
- Audio worker: sends audio samples to PortAudio

Live reception and file playback share the same decode and audio workers.

### Tests

Build the program with CMake and run the tests with ctest:
```
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

Currently implemented tests are reception of a modulated tone and command line history navigation.