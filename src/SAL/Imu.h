#ifndef IMU_H
#define IMU_H

#include "StdTypes.h"

class ApplicationController;
class Imu
{
public:
    Imu(ApplicationController* app, IMU id);
    void setParam(int param, float value);
    float getValue(int param);
    void checkState();
private:
    ApplicationController* m_app;
    IMU_STATE m_imuState;
    IMU m_id;
    int m_lastShockTime;
    float m_imuParam[MAX_IMU_PARAM];
};

#endif // IMU_H
