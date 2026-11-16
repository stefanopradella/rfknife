#pragma once

#include <portaudio.h>

#include <span>

class AudioOutput {
 public:
    AudioOutput(double sampleRate, int channels = 1);
    ~AudioOutput();

	AudioOutput(const AudioOutput&) = delete;
	AudioOutput& operator=(const AudioOutput&) = delete;

    void write(std::span<const float> samples);

    std::size_t underflowCount() const noexcept {
        return m_underflowCount;
    }
 private:
    PaStream* stream_ = nullptr;
	int channels_ = 1;
    bool started_ = false;
    std::size_t m_underflowCount = 0;
};

