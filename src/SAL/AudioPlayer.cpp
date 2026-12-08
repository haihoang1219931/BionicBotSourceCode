#include "AudioPlayer.h"
#include "ApplicationController.h"

AudioPlayer::AudioPlayer(ApplicationController* app)
    : m_app(app),
      m_state(AUDIO_IDLE) {
}

AudioPlayer::~AudioPlayer() {
    stop();
}

bool AudioPlayer::play(const char* filePath) {
    stop();
    if (!m_app || !filePath) {
        m_state = AUDIO_ERROR;
        return false;
    }

    if (m_app->startAudioFile(filePath)) {
        m_state = AUDIO_PLAYING;
        return true;
    }

    m_state = AUDIO_ERROR;
    return false;
}

void AudioPlayer::pause() {
    if (m_state == AUDIO_PLAYING) {
        m_state = AUDIO_PAUSED;
    }
}

void AudioPlayer::resume() {
    if (m_state == AUDIO_PAUSED) {
        m_state = AUDIO_PLAYING;
    }
}

void AudioPlayer::stop() {
    if (m_state != AUDIO_IDLE && m_app) {
        m_app->stopAudioFile();
    }
    m_state = AUDIO_IDLE;
}

AUDIO_STATE AudioPlayer::currentState() const {
    return m_state;
}

bool AudioPlayer::isPlaying() const {
    return m_state == AUDIO_PLAYING;
}

void AudioPlayer::audioPlayerMainFuntion() {
    if (m_state != AUDIO_PLAYING || !m_app) {
        return;
    }

    // Advance one frame/chunk via platform implementation:
    //  1 = still playing, 0 = finished (EOF), -1 = error
    int status = m_app->stepAudioDecode();
    if (status == 0) {
        m_app->stopAudioFile();
        m_state = AUDIO_DONE;
    } else if (status < 0) {
        m_app->stopAudioFile();
        m_state = AUDIO_ERROR;
    }
}
