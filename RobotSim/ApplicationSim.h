#ifndef APPLICATIONSIM_H
#define APPLICATIONSIM_H

#include "../src/SAL/ApplicationController.h"
#include <QMediaPlayer>
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
#include <QAudioOutput>
#endif

class MainProcess;

class ApplicationSim : public ApplicationController
{
public:
    ApplicationSim(MainProcess* mainProcess);
    ~ApplicationSim();

    void initRobot() override;
    int printf(const char *fmt, ...) override;
    void msleep(int millis) override;
    long getSystemTime() override;
    void enableHardwareTimer(bool enable) override;
    void enableMotor(MOTOR motorID, bool enable) override;
    void setMotorAngle(MOTOR motorID, int angle) override;
    bool isButtonPressed(TOUCH touchID) override;
    bool getImuParam(IMU imuID, float* paramArray) override;

    // Audio Simulation Overrides
    bool startAudioFile(const char* filePath) override;
    int stepAudioDecode() override;
    void stopAudioFile() override;

    void setButtonPress(TOUCH touchID, bool pressed);
    void simulateShock(IMU imuID);
    int touchState(TOUCH touchID);

private:
    MainProcess* m_mainProcess;
    bool m_touchSimList[MAX_TOUCH];
    float m_imuSimList[MAX_IMU];
    char m_command[MAX_COMMAND_LENGTH];

    // Qt Audio Simulation Members
    QMediaPlayer* m_mediaPlayer = nullptr;
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    QAudioOutput* m_audioOutput = nullptr;
#endif
    bool m_simAudioError = false;
};

#endif // APPLICATIONSIM_H
