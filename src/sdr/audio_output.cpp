#include "sdr/audio_output.hpp"

#include <cstddef>
#include <iostream>
#include <stdexcept>
#include <string>

AudioOutput::AudioOutput(double sampleRate, int channels)
    : channels_(channels) {
    if (sampleRate <= 0.0 || channels_ <= 0) {
        throw std::invalid_argument("Invalid audio format");
    }

    PaError error = Pa_Initialize();

    if (error != paNoError) {
        throw std::runtime_error(Pa_GetErrorText(error));
    }

    const PaDeviceIndex device = Pa_GetDefaultOutputDevice();

    if (device == paNoDevice) {
        Pa_Terminate();
        throw std::runtime_error("No audio output device available");
    }

    const PaDeviceInfo* deviceInfo = Pa_GetDeviceInfo(device);
    PaStreamParameters outputParameters{};
    outputParameters.device = device;
    outputParameters.channelCount = channels_;
    outputParameters.sampleFormat = paFloat32;
    outputParameters.suggestedLatency = 0.2;

    error = Pa_OpenStream(
        &stream_,
        nullptr,
        &outputParameters,
        sampleRate,
        paFramesPerBufferUnspecified,
        paNoFlag,
        nullptr,
        nullptr
    );
    if (error != paNoError) {
        Pa_Terminate();
        throw std::runtime_error(Pa_GetErrorText(error));
    }
}

AudioOutput::~AudioOutput() {
    if (stream_ != nullptr) {
        if (started_) {
            Pa_StopStream(stream_);
        }

        Pa_CloseStream(stream_);
    }

    Pa_Terminate();
}

void AudioOutput::write(std::span<const float> samples) {
    if (samples.empty()) {
        return;
    }

    /* Check that the number of samples is consistent with the channel number */
    if (samples.size() % static_cast<std::size_t>(channels_) != 0) {
        throw std::runtime_error("Incomplete audio frame");
    }

    if (!started_) {
        const PaError error = Pa_StartStream(stream_);

        if (error != paNoError) {
            throw std::runtime_error(Pa_GetErrorText(error));
        }

        started_ = true;
    }

    const unsigned long frames =
        static_cast<unsigned long>(samples.size() / static_cast<std::size_t>(channels_));

    const PaError error = Pa_WriteStream(stream_, samples.data(), frames);

    if (error == paOutputUnderflowed) {
        
        m_underflowCount++;
        if (m_underflowCount== 1 || m_underflowCount % 10 == 0) {
            std::cerr << "Warning: audio output underflow number: " << m_underflowCount << "\n" ;
        }
    } else if (error != paNoError) {
        throw std::runtime_error(Pa_GetErrorText(error));
    }
}
