
#include "app/live_ui.hpp"

#include <chrono>

int main() {
    const LiveDisplayData data{
        .frequency = 88.1e6,
        .IQSampleRate = 240000,
        .audioSampleRate = 48000
    };

    LiveUI ui;

    auto nextRefresh = std::chrono::steady_clock::now();

    while (true) {
        const auto now = std::chrono::steady_clock::now();

        if (now >= nextRefresh) {
            ui.render(data);
            nextRefresh = now + std::chrono::seconds(1);
        }

        const int key = ui.readKey();

        if (key == 'q' || key == 'Q') {
            break;
        }
    }

    return 0;
}
