#include "app/live_ui.hpp"

#include <algorithm>
#include <curses.h>
#include <stdexcept>

LiveUI::LiveUI() {
    if (initscr() == nullptr) {
        throw std::runtime_error("Failed to initialize terminal UI");
    }

    cbreak();
    noecho();
    keypad(stdscr, TRUE);
    curs_set(0);

    // Wait at most 100 ms for keyboard input.
    timeout(100);
}

LiveUI::~LiveUI() {
    endwin();
}

void LiveUI::render(const LiveDisplayData& data) {
    erase();

    int rows;
    int columns;
    getmaxyx(stdscr, rows, columns);

    auto minimumRows = data.showStats ? minimumRowsFull : minimumRowsCompact;

    if (rows < minimumRows || columns < minimumColumns) {
        curs_set(0);
        mvaddstr(0, 0, "Terminal too small. Please resize.");
        refresh();
        return;
    }

    // Title
    const char* title = " RFKNIFE ";
    const int titleWidth = 9;
    const int titleColumn = (columns - titleWidth) / 2;

    mvhline(1, 2, ACS_HLINE, columns - 4);

    attron(A_BOLD);
    mvaddstr(1, titleColumn, title);
    attroff(A_BOLD);

    // Receiver
    mvaddstr(3, 4, "FM | LIVE");

    attron(A_BOLD);
    mvprintw(5, 4, "FREQUENCY: %.2f MHz", data.frequency / 1e6);
    attroff(A_BOLD);

    mvprintw(7, 4, "IQ sample rate : %.0f kS/s",
             data.IQSampleRate / 1e3);

    mvprintw(8, 4, "Audio rate     : %.0f kHz",
             data.audioSampleRate / 1e3);

    if (data.showStats) {// Performance statistics
        const auto& stats = data.stats;

        const double meanRead = stats.readBlocks > 0
            ? 1000.0 * stats.readSeconds / stats.readBlocks
            : 0.0;

        const double meanDecode = stats.decodedBlocks > 0
            ? 1000.0 * stats.decodeSeconds / stats.decodedBlocks
            : 0.0;

        mvhline(10, 2, ACS_HLINE, columns - 4);
        mvaddstr(11, 4, "PERFORMANCE");

        mvprintw(12, 4, "IQ blocks acquired : %llu",
                static_cast<unsigned long long>(stats.readBlocks));

        mvprintw(13, 4, "IQ blocks decoded  : %llu",
                static_cast<unsigned long long>(stats.decodedBlocks));

        mvprintw(14, 4, "Mean SDR read      : %.2f ms", meanRead);
        mvprintw(15, 4, "Mean DSP time      : %.2f ms", meanDecode);

        mvprintw(16, 4, "IQ queue           : %zu (peak %zu)",
                data.IQQueueDepth, stats.maxIQQueueDepth);

        mvprintw(17, 4, "Audio queue        : %zu (peak %zu)",
                data.audioQueueDepth, stats.maxAudioQueueDepth);

        mvprintw(18, 4, "Audio underflows   : %llu",
                static_cast<unsigned long long>(stats.audioUnderflows));

        mvprintw(19, 4, "Dropped audio      : %llu",
                static_cast<unsigned long long>(stats.droppedAudioBlocks));
    }

    // Status line
    mvhline(rows - 6, 2, ACS_HLINE, columns - 4);
    if (data.statusMessage.has_value()) {
        const std::string& message = *data.statusMessage;
        mvaddstr(rows - 5, 2, message.c_str());
    } else {
        mvaddstr(rows - 5, 2, "");
    }

    // Command line
    mvhline(rows - 4, 2, ACS_HLINE, columns - 4);
    mvaddstr(rows - 3, 2, "COMMAND | Enter: run | q/quit: exit");

    renderCommandLine();
    refresh();
}

int LiveUI::readKey() {
    return getch();
}

std::optional<std::string> LiveUI::readCommand() {
    const int key = readKey();

    if (key == ERR) {
        return std::nullopt;
    }

    /* Handle command history with arrow keys up/down */
    if (key == KEY_DOWN) {
        /* Avoid deleting the current command line  if down is pressed while typing */
        if (commandHistory.atPrompt()) {
            return std::nullopt;
        }

        m_commandLine = commandHistory.newer();
        renderCommandLine();
        refresh();
        return std::nullopt;
    }
    if (key == KEY_UP) {
        m_commandLine = commandHistory.older();
        renderCommandLine();
        refresh();
        return std::nullopt;
    }

    if (key == '\n' || key == '\r' || key == KEY_ENTER) {
        std::string command = m_commandLine;
        m_commandLine.clear();

        renderCommandLine();
        refresh();

        return command;
    }

    if (key == KEY_BACKSPACE || key == '\b' || key == 127) {
        if (!m_commandLine.empty()) {
            m_commandLine.pop_back();
        }
    } else if (key >= 32 && key <= 126) {
        if (m_commandLine.size() < maxCommandLength) {
            m_commandLine.push_back(static_cast<char>(key));
        }
    } else {
        return std::nullopt;
    }

    renderCommandLine();
    refresh();

    return std::nullopt;
}

// ======= Private methods =======
void LiveUI::renderCommandLine() {
    int rows;
    int columns;
    getmaxyx(stdscr, rows, columns);

    constexpr int promptColumn = 4;
    constexpr int textColumn = promptColumn + 2;

    const int row = rows - 2;
    const auto available = static_cast<std::size_t>(std::max(0, columns - textColumn - 2));
    const auto visible = std::min(m_commandLine.size(), available);
    const auto first = m_commandLine.size() - visible;

    move(row, promptColumn);
    clrtoeol();
    addstr("> ");
    addnstr(m_commandLine.c_str() + first, static_cast<int>(visible));

    curs_set(1);
}
