#include "app/command_history.hpp"

/* Push a new command into the history */
void CommandHistory::push(std::string_view command) {
    m_commandHistory[m_writePointer].assign(command);
    if (++m_writePointer == m_queueDepth) {
        m_writePointer = 0;
    }

    m_readPointer = m_queueDepth;
}

void CommandHistory::increaseReadPointer() {
    if (m_readPointer == m_queueDepth) {
        return;
    }
    if (++m_readPointer == m_queueDepth) {
        m_readPointer = 0;
    }
    if (m_readPointer == m_writePointer) {
        m_readPointer = m_queueDepth;
    }
}

/* Decrease the read pointer, with a guard against wrap-around */
void CommandHistory::decreaseReadPointer() {
    if (m_readPointer == m_queueDepth) {
        m_readPointer = m_writePointer;
    } else if (m_readPointer == m_writePointer) {
        return;
    }

    if (m_readPointer == 0) {
        m_readPointer = m_queueDepth - 1;
    } else {
        --m_readPointer;
    }
}

/* Get the older command in the queue */
std::string_view CommandHistory::older() {
    decreaseReadPointer();
    return m_commandHistory[m_readPointer];
}

/* Get the newer command in the queue */
std::string_view CommandHistory::newer() {
    increaseReadPointer();
    /* If read pointer is already at present prompt, do nothing */
    if (m_readPointer == m_queueDepth) {
        return {};
    }
    return m_commandHistory[m_readPointer];
}
