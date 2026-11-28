#ifndef MAINPROCESS_H
#define MAINPROCESS_H

#include <QObject>
#include <QThread>
#include <QTimer>
#include <QMutex>
#include <QWaitCondition>
#include <QList>

class HardwareTimerSim;
class ApplicationSim;
class VideoRender;
namespace FaceParams {
    Q_NAMESPACE
    enum FACE_PARAM {
        EYE_LEFT_X,
        EYE_LEFT_Y,
        EYE_LEFT_W,
        EYE_LEFT_H,
        EYE_LEFT_LID_Y,
        EYE_LEFT_LID_ANGLE,
        EYE_RIGHT_X,
        EYE_RIGHT_Y,
        EYE_RIGHT_W,
        EYE_RIGHT_H,
        EYE_RIGHT_LID_Y,
        EYE_RIGHT_LID_ANGLE,
        MOUTH_X,
        MOUTH_Y,
        MOUTH_W,
        MOUTH_H,
        MAX_FACE_PARAM
    };
    Q_ENUM_NS(FACE_PARAM)
}
class MainProcess : public QObject
{
    Q_OBJECT
public:
    explicit MainProcess(QObject *parent = nullptr);
    ~MainProcess();
    void syncRobot();

public:
    Q_INVOKABLE void setEmotionMode(int newMode);
    Q_INVOKABLE void setEmotion(int emotion, bool enableMotor = true);
    Q_INVOKABLE void setFaceParam(int paramId, int value);
public Q_SLOTS:
    void setListAngle(int motorID, float angle);

Q_SIGNALS:
    void listAngleChanged(QVariantList listAngle);

public Q_SLOTS:
    void taskLoop();
    void startService();
    void stopService();
    void setRender(VideoRender* render);
    void updateScreen();
    void pause(bool pause);
    void enableHardwareTimer(bool enable);
    void changeSleepTime(int sleepTime);
    void changeTimerPeriodMotion(int sleepTime);
    void changeTimerPeriodInput(int sleepTime);
private:
    unsigned char m_renderData[93110400]; // 1920x1080 I420
    ApplicationSim* m_application;
    HardwareTimerSim* m_hardwareTimer;
    VideoRender* m_render = nullptr;
    float m_captureStep;
    QVariantList m_listAngle;
    QTimer *m_timer;
};

#endif // MAINPROCESS_H
