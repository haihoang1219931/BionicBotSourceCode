#include "ApplicationSim.h"
#include "MainProcess.h"
#include "../src/SAL/SmoothMotion.h"
#include "../src/SAL/Button.h"
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QUrl>
#include <stdio.h>
#include <stdarg.h>
#ifdef __linux__
#include <time.h>
#include <string.h>
#elif _WIN32
#include <time.h>
#include <windows.h>
#else
#endif

ApplicationSim::ApplicationSim(MainProcess* mainProcess)
    : m_mainProcess(mainProcess)
{
    memset(m_command, 0x00U, sizeof(m_command));
    initRobot();
    m_motionList[MOTOR_HEAD]->setCurrentAngle(0);
    m_motionList[MOTOR_ARM_LEFT]->setCurrentAngle(0);
    m_motionList[MOTOR_ARM_RIGHT]->setCurrentAngle(0);
    m_motionList[MOTOR_BODY]->setCurrentAngle(0);
    m_touchSimList[TOUCH_HEAD] = false;
    m_touchSimList[TOUCH_BACK] = false;
    m_touchSimList[TOUCH_BELLY] = false;
    m_touchSimList[BUTTON_HEART] = false;
}

ApplicationSim::~ApplicationSim()
{
    stopAudioFile();
    delete m_mediaPlayer;
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    delete m_audioOutput;
#endif
}

#define FREQUENCY_TIMER1 1250.0f
void ApplicationSim::initRobot()
{
    if (!m_mediaPlayer) {
        m_mediaPlayer = new QMediaPlayer();
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
        m_audioOutput = new QAudioOutput();
        m_audioOutput->setVolume(0.8f); // 80% simulator volume
        m_mediaPlayer->setAudioOutput(m_audioOutput);
#else
        m_mediaPlayer->setVolume(80);
#endif
    }
}

bool ApplicationSim::startAudioFile(const char* filePath)
{
    if (!m_mediaPlayer || !filePath) {
        return false;
    }

    stopAudioFile();
    m_simAudioError = false;

    QString pathStr = QString::fromUtf8(filePath);
    // Map ESP32 "/sdcard/..." path to local "<appDir>/sdcard/..." folder
    if (pathStr.startsWith("/sdcard/")) {
        pathStr = QCoreApplication::applicationDirPath() + pathStr;
    }

    QFileInfo fileInfo(pathStr);
    if (!fileInfo.exists() || !fileInfo.isFile()) {
        this->printf("SimAudio: File not found: %s\r\n", qPrintable(fileInfo.absoluteFilePath()));
        m_simAudioError = true;
        return false;
    }

    this->printf("SimAudio: Playing %s\r\n", qPrintable(fileInfo.absoluteFilePath()));

#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    m_mediaPlayer->setSource(QUrl::fromLocalFile(fileInfo.absoluteFilePath()));
#else
    m_mediaPlayer->setMedia(QUrl::fromLocalFile(fileInfo.absoluteFilePath()));
#endif

    m_mediaPlayer->play();
    return true;
}

int ApplicationSim::stepAudioDecode()
{
    if (!m_mediaPlayer || m_simAudioError) {
        return -1;
    }

#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    if (m_mediaPlayer->error() != QMediaPlayer::NoError) {
        this->printf("SimAudio Error: %s\r\n", qPrintable(m_mediaPlayer->errorString()));
        return -1;
    }
    QMediaPlayer::PlaybackState state = m_mediaPlayer->playbackState();
    if (state == QMediaPlayer::PlayingState) {
        return 1; // Still playing
    }
    if (state == QMediaPlayer::StoppedState &&
        m_mediaPlayer->mediaStatus() == QMediaPlayer::EndOfMedia) {
        return 0; // Finished
    }
    return 1; // Loading / buffering
#else
    if (m_mediaPlayer->error() != QMediaPlayer::NoError) {
        this->printf("SimAudio Error: %s\r\n", qPrintable(m_mediaPlayer->errorString()));
        return -1;
    }
    QMediaPlayer::State state = m_mediaPlayer->state();
    if (state == QMediaPlayer::PlayingState) {
        return 1;
    }
    if (state == QMediaPlayer::StoppedState &&
        m_mediaPlayer->mediaStatus() == QMediaPlayer::EndOfMedia) {
        return 0;
    }
    return 1;
#endif
}

void ApplicationSim::stopAudioFile()
{
    if (m_mediaPlayer) {
        m_mediaPlayer->stop();
    }
}

int ApplicationSim::printf(const char *fmt, ...)
{
    char buffer[256];
    va_list args;
    va_start(args, fmt);
    int rc = vsprintf(buffer, fmt, args);
    va_end(args);
    ::printf("%s",buffer);
    fflush(stdout);
    return rc;
}

void ApplicationSim::msleep(int millis)
{
#ifdef __linux__
    //linux code goes here
    struct timespec ts = { millis / 1000, (millis % 1000) * 1000 * 1000 };
    nanosleep(&ts, NULL);
#elif _WIN32
    // windows code goes here
    Sleep(millis);
#else
#endif
}

long ApplicationSim::getSystemTime()
{
#ifdef USE_HARD_TIMER
#ifdef __linux__
    struct timeval curTime;
    gettimeofday(&curTime, NULL);
    return (curTime.tv_usec + curTime.tv_sec*1000000);
#elif _WIN32
    struct timeb curTime;
    ftime(&curTime);
    return (long)(1000*curTime.time + curTime.millitm);
#else
    return 0;
#endif
#else
    return m_appTimer;
#endif
}

void ApplicationSim::enableHardwareTimer(bool enable)
{
    m_mainProcess->enableHardwareTimer(enable);
}

void ApplicationSim::enableMotor(MOTOR motorID, bool enable)
{

}

void ApplicationSim::setMotorAngle(MOTOR motorID, int angle)
{
    Q_UNUSED(motorID);
    Q_UNUSED(angle);
}

bool ApplicationSim::isButtonPressed(TOUCH touchID)
{
    return m_touchList[touchID];
}

bool ApplicationSim::getImuParam(IMU imuID, float* paramArray)
{
    for(int paramID = 0; paramID < MAX_IMU_PARAM; paramID ++) {
        paramArray[paramID] = m_imuSimList[paramID];
    }
    return true;
}

void ApplicationSim::setButtonPress(TOUCH touchID, bool pressed)
{
    m_touchSimList[touchID] = pressed;
}

void ApplicationSim::simulateShock(IMU imuID)
{
    for(int paramID = 0; paramID < MAX_IMU_PARAM; paramID ++) {
        m_imuSimList[paramID] = 4096;
    }
}

int ApplicationSim::touchState(TOUCH touchID)
{
    return m_touchList[touchID]->buttonState();
}
