#include "app/command_history.hpp"

#include <cassert>

// Build from the repository root and run the resulting executable.
// c++ -std=c++20 -Isrc src/app/command_history.cpp tests/command_history_test.cpp -o /tmp/history-test
int main() {
    CommandHistory history;
    assert(history.atPrompt());
    assert(history.newer().empty());
    assert(history.older().empty());
    assert(!history.atPrompt());

    constexpr std::string_view firstCommand =
        "This command is long enough to require a heap allocation";
    history.push(firstCommand);
    assert(history.atPrompt());
    assert(history.older() == firstCommand);
    assert(!history.atPrompt());
    assert(history.newer().empty());
    assert(history.atPrompt());
    assert(history.newer().empty());

    history.push("B");
    history.push("C");
    assert(history.older() == "C");
    assert(history.older() == "B");
    assert(history.newer() == "C");
    assert(history.newer().empty());
    assert(history.older() == "C");
    assert(history.older() == "B");
    assert(history.older() == firstCommand);
    assert(history.older().empty());

    CommandHistory wrappedHistory;
    constexpr std::string_view commands[] = {"A", "B", "C", "D", "E", "F", "G", "H", "I", "J"};
    for (const auto command : commands) {
        wrappedHistory.push(command);
    }

    constexpr std::string_view olderCommands[] = {"J", "I", "H", "G", "F", "E", "D", "C"};
    for (const auto command : olderCommands) {
        assert(wrappedHistory.older() == command);
    }
    assert(wrappedHistory.older() == "C");

    constexpr std::string_view newerCommands[] = {"D", "E", "F", "G", "H", "I", "J"};
    for (const auto command : newerCommands) {
        assert(wrappedHistory.newer() == command);
    }
    assert(wrappedHistory.newer().empty());
    assert(wrappedHistory.newer().empty());
    assert(wrappedHistory.older() == "J");
    assert(wrappedHistory.older() == "I");
    wrappedHistory.push("K");
    assert(wrappedHistory.older() == "K");
}
