#ifndef AUDIOPLAYER_H
#define AUDIOPLAYER_H

class ApplicationController;

enum AUDIO_STATE {
    AUDIO_IDLE = 0,
    AUDIO_PLAYING,
    AUDIO_PAUSED,
    AUDIO_DONE,
    AUDIO_ERROR
};

class AudioPlayer {
public:
    explicit AudioPlayer(ApplicationController* app);
    ~AudioPlayer();

    bool play(const char* filePath);
    void pause();
    void resume();
    void stop();

    AUDIO_STATE currentState() const;
    bool isPlaying() const;

    // Called repeatedly by ApplicationController::executeAudioLoop()
    void audioPlayerMainFuntion();

private:
    ApplicationController* m_app;
    AUDIO_STATE m_state;
};

#endif // AUDIOPLAYER_H
