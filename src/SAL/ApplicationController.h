#ifndef APPLICATIONCONTROLLER_H
#define APPLICATIONCONTROLLER_H

#include "StdTypes.h"

class Imu;
class Button;
class SmoothMotion;
class EmotionDisplay;
class AudioPlayer;

class ApplicationController
{
public:
    explicit ApplicationController();
    virtual ~ApplicationController();
    
    EmotionDisplay *emotion();
    void loop();
    void loopAutoMode();
    void loopTestDisplayMode();
    void loopTestBotMode();
    EMOTION currentEmotion();
    void setEmotion(EMOTION emotion, bool enableMotor = true);
    void setEmotionMode(EMOTION_MODE newMode);
    virtual void initRobot() = 0;
    virtual int printf(const char *fmt, ...) = 0;
    virtual void msleep(int millis) = 0;
    virtual long getSystemTime() = 0;
    virtual void enableHardwareTimer(bool enable) = 0;
    virtual void enableMotor(MOTOR motorID, bool enable) = 0;
    virtual void setMotorAngle(MOTOR motorID, int angle) = 0;
    virtual bool isButtonPressed(TOUCH touchID) = 0;
    virtual bool getImuParam(IMU imuID, float* paramArray) = 0;
    virtual bool startAudioFile(const char* filePath) = 0;
    virtual int stepAudioDecode() = 0;
    virtual void stopAudioFile() = 0;
    bool playAudio(const char* filePath);
    void stopAudio();
    bool isAudioPlaying() const;
    void shockDetected(IMU imuID, float totalG);
    void petDetected(TOUCH touchID, int elapseTime);
    int getScreenWidth();
    int getScreenHeight();
    unsigned char* getScreenData();
    float currentAngle(MOTOR motorID);
    void executeTimeLoop();
    void executeMotionLoop();
    void executeAudioLoop();
    void executeOledLoop();
    void executeInputLoop();

private:
    EMOTION_STATE emotionTask();

protected:
    EMOTION_MODE m_emotionMode;
    int m_appTimer;
    EMOTION m_currEmotion;
    EMOTION m_nextEmotion;
    bool m_enableMotor;
    Imu* m_imuList[MAX_IMU];
    Button* m_touchList[MAX_TOUCH];
    SmoothMotion* m_motionList[MAX_MOTOR];
    EmotionDisplay* m_emotionDisplay;
    AudioPlayer* m_audioPlayer;
    EmotionParam m_emotionList[MAX_EMOTION];
};

#endif // APPLICATIONCONTROLLER_H
