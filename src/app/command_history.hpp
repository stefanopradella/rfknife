#pragma once

#include <array>
#include <string>
#include <string_view>

class CommandHistory {
    public:
        void push(std::string_view command);
        std::string_view older();
        std::string_view newer();
        bool atPrompt() const {
            return m_readPointer == m_queueDepth;
        }
        void increaseReadPointer();
        void decreaseReadPointer();
    private:
        static constexpr std::size_t m_queueDepth = 8;
        std::array<std::string, m_queueDepth> m_commandHistory;
        std::size_t m_writePointer = 0;

        /* read pointer starts outside the bound, this represents the blank prompt being typed */
        std::size_t m_readPointer = m_queueDepth;
};
