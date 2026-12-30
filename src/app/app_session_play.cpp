#include "app/app_session.hpp"
#include "decoder_factory.hpp"
#include "sdr/iq_file_source.hpp"

/* Start a batch play from file */
void AppSession::playBatch() {
    startPlay();

    {
        std::ostringstream message;
        message << "Started playing IQ file " << m_options.inputFilename;
        print(message.str());
    }

    waitForPlay();

    {
        std::ostringstream message;
        message << "Play ended succesfully";
        print(message.str());
    }
}

void AppSession::startPlay() {
    if (m_options.inputFilename.empty()) {
        throw std::runtime_error("input not set, required for play mode");
    }

    m_fileSource.emplace(m_options.inputFilename);
    m_decoder = createDecoder(m_options);

    m_audioFormat = m_decoder->audioFormat();
    m_audioOutput.emplace(m_audioFormat.sampleRate, m_audioFormat.channels);

    m_workerError = nullptr;
    m_inputFinished = false;
    m_decodeFinished = false;
    m_stopping = false;

    m_captureThread = std::jthread(&AppSession::fileIQProducerLoop, this);
    m_decodeThread = std::jthread(&AppSession::decodeLoop, this);
    m_audioThread = std::jthread(&AppSession::audioLoop, this);
}

void AppSession::waitForPlay() {
    /* Mind that join order matters */
    m_captureThread.join();
    m_decodeThread.join();
    m_audioThread.join();

    m_audioOutput.reset();
    m_decoder.reset();
    m_fileSource.reset();

    /* Explicitly clean the queues to avoid stale blocks if one worker crashes during operation.
    Then handle and cleanup eventual worker errors. */
    m_IQQueue.clear();
    m_audioQueue.clear();

    rethrowWorkerError();
}

/* Worker code: read samples from file and push to IQ queue */
void AppSession::fileIQProducerLoop() {

    try {
        while (!m_stopping.load()) {
            std::vector<std::uint8_t> buffer(bytesPerBlock);
            const std::size_t bytesRead = m_fileSource->read(buffer);

            if (bytesRead == 0) {
                break;
            }

            if (bytesRead % bytesPerSample != 0) {
                throw std::runtime_error("Invalid CU8 file: incomplete IQ sample");
            }

            buffer.resize(bytesRead);

            enqueueIQBlock(std::move(buffer));
        }

        /* At EOF, notify the downstream threads to consume queue */
        {
            std::lock_guard lock(m_IQMutex);
            m_inputFinished = true;
            m_IQReady.notify_one();
        }
    } catch (...) {
        reportWorkerFailure();
    }
}