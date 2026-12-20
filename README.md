# rfknife

rfknife is a C++20 software-defined radio receiver for broadcast FM. It can
receive audio live from an RTL-SDR dongle, record raw IQ samples, and demodulate
recordings for playback.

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

At the receiver prompt, type `frequency 101.5e6` and press Enter to retune. Use
`stats on` to show performance statistics, `stop` to stop reception, and `quit`
to exit. Running `./build/rfknife` without arguments opens the same prompt. Set
the frequency there and enter `start` when ready.

### Record and replay IQ

Record 10 seconds of raw IQ at 100 MHz. CU8 stores interleaved unsigned 8-bit
I and Q values. FM playback requires a recording captured at 240 kS/s.

```sh
./build/rfknife record --frequency 100e6 --sampleRate 240000 --seconds 10 --output station.cu8
./build/rfknife play --input station.cu8
```

Playback sends the demodulated audio to the default audio output. Run
`./build/rfknife --help` for the command reference.
