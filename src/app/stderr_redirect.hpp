#pragma once

#include <optional>
#include <string>

class StderrRedirect {
 public:
    explicit StderrRedirect(const std::optional<std::string>& logFilename);
    ~StderrRedirect() noexcept;

    StderrRedirect(const StderrRedirect&) = delete;
    StderrRedirect& operator=(const StderrRedirect&) = delete;

 private:
    int m_savedStderr;
};
