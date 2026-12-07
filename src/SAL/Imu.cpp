#include "ApplicationController.h"
#include "Imu.h"
#include <math.h>
#define SHOCK_THRESHOLD_G 2.5
#define COOLDOWN_MS 500

Imu::Imu(ApplicationController* app, IMU id):
    m_app(app),
    m_imuState(IMU_NOMAL),
    m_id(id),
    m_lastShockTime(0)
{

}

void Imu::setParam(int param, float value)
{
    m_imuParam[param] = value;
}

float Imu::getValue(int param)
{
    return m_imuParam[param];
}

void Imu::checkState()
{
    float imuDataArray[MAX_IMU_PARAM];
    if(m_app->getImuParam(m_id,imuDataArray)) {
        for(int paramID = 0; paramID < MAX_IMU_PARAM; paramID++) {
            setParam(paramID,imuDataArray[paramID]);
        }
    } else {
        return;
    }
    float ax = m_imuParam[IMU_AX] / 4096.0;
    float ay = m_imuParam[IMU_AY] / 4096.0;
    float az = m_imuParam[IMU_AZ] / 4096.0;
    float totalG = sqrt(ax * ax + ay * ay + az * az);
    long currentTime = m_app->getSystemTime();
    if(totalG > SHOCK_THRESHOLD_G && currentTime - m_lastShockTime > COOLDOWN_MS) {
        m_lastShockTime = currentTime;
        m_app->shockDetected(m_id,totalG);
    }
}
