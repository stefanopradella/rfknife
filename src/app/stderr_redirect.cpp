#include "app/stderr_redirect.hpp"

#include <cerrno>
#include <fcntl.h>
#include <stdexcept>
#include <system_error>
#include <unistd.h>

namespace {

bool redirectStderr(int descriptor) noexcept {
    int result;
    do {
        result = ::dup2(descriptor, STDERR_FILENO);
    } while (result == -1 && errno == EINTR);

    return result != -1;
}

}  // namespace

StderrRedirect::StderrRedirect(const std::optional<std::string>& logFilename) {
    if (logFilename && (logFilename->empty() || logFilename->find('\0') != std::string::npos)) {
        throw std::invalid_argument("Invalid log filename");
    }

    m_savedStderr = ::fcntl(STDERR_FILENO, F_DUPFD_CLOEXEC, STDERR_FILENO + 1);
    if (m_savedStderr == -1) {
        throw std::system_error(errno, std::generic_category(), "Saving standard error");
    }

    const char* path = logFilename ? logFilename->c_str() : "/dev/null";
    int flags = O_WRONLY | O_CLOEXEC;
    if (logFilename) {
        flags |= O_CREAT | O_APPEND;
    }

    const int destination = ::open(path, flags, 0600);
    if (destination == -1) {
        const int error = errno;
        ::close(m_savedStderr);
        throw std::system_error(error, std::generic_category(), std::string("Opening ") + path);
    }

    if (!redirectStderr(destination)) {
        const int error = errno;
        ::close(destination);
        ::close(m_savedStderr);
        throw std::system_error(error, std::generic_category(), "Redirecting standard error");
    }

    ::close(destination);
}

StderrRedirect::~StderrRedirect() noexcept {
    if (!redirectStderr(m_savedStderr)) {
        constexpr char message[] = "rfknife: could not restore standard error\n";
        ssize_t written;
        do {
            written = ::write(m_savedStderr, message, sizeof(message) - 1);
        } while (written == -1 && errno == EINTR);
    }

    ::close(m_savedStderr);
}
