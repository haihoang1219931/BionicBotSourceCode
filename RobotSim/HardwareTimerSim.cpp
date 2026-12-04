#include "HardwareTimerSim.h"
#include "ApplicationSim.h"
#include "src/SAL/StdTypes.h"

HardwareTimerSim::HardwareTimerSim(QObject *parent) : QObject(parent)
{
    m_timerMotion = new QTimer(this);
    connect(m_timerMotion, &QTimer::timeout, this, &HardwareTimerSim::taskLoopMotion);
    m_timerInput = new QTimer(this);
    connect(m_timerInput, &QTimer::timeout, this, &HardwareTimerSim::taskLoopInput);
}

void HardwareTimerSim::setApplication(ApplicationSim* app)
{
    m_app = app;
}

void HardwareTimerSim::setIntervalMotion(int millis)
{
    m_timerMotion->setInterval(millis);
}

void HardwareTimerSim::setIntervalInput(int millis)
{
    m_timerInput->setInterval(millis);
}

void HardwareTimerSim::enableTaskMotion(bool enable)
{
    if (!enable) {
        m_timerMotion->stop();
    } else {
        m_timerMotion->start();
    }
}

void HardwareTimerSim::enableTaskInput(bool enable)
{
    if (!enable) {
        m_timerInput->stop();
    } else {
        m_timerInput->start();
    }
}

void HardwareTimerSim::taskLoopMotion()
{
    m_app->executeTimeLoop();
    m_app->executeMotionLoop();
    m_app->executeAudioLoop();
    m_app->executeOledLoop();
    m_app->executeInputLoop();
    Q_EMIT faceLoopUpdated();
}

void HardwareTimerSim::taskLoopInput()
{
    m_app->executeInputLoop();
}
