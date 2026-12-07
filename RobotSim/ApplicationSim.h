#ifndef APPLICATIONSIM_H
#define APPLICATIONSIM_H

#include "../src/SAL/ApplicationController.h"
class MainProcess;
class ApplicationSim: public ApplicationController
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
    void setButtonPress(TOUCH touchID, bool pressed);
    void simulateShock(IMU imuID);
    int touchState(TOUCH touchID);
private:
    MainProcess* m_mainProcess;
    bool m_touchSimList[MAX_TOUCH];
    float m_imuSimList[MAX_IMU];
    char m_command[MAX_COMMAND_LENGTH];
};

#endif // APPLICATIONSIM_H
