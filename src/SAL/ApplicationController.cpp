#include "ApplicationController.h"
#include "Imu.h"
#include "Button.h"
#include "SmoothMotion.h"
#include "EmotionDisplay.h"
#include "AudioPlayer.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>

#define ROBOT_VERSION "1.0.0"
#define DISPLAY_WIDTH 128
#define DISPLAY_HEIGH 64
ApplicationController::ApplicationController()
{
    for(int i=0; i< (int)MAX_TOUCH; i++) {
        m_touchList[i] = new Button((TOUCH)i,this);
    }
    for(int i=0; i< (int)MAX_MOTOR; i++) {
        m_motionList[i] = new SmoothMotion((MOTOR)i, this);
    }
    for(int i=0; i< (int)MAX_IMU; i++) {
        m_imuList[i] = new Imu((IMU)i, this);
    }
    m_emotionDisplay = new EmotionDisplay(this, DISPLAY_WIDTH, DISPLAY_HEIGH);
    m_audioPlayer = new AudioPlayer(this);
    m_emotionMode = EMOTION_TEST_DISPLAY;
    m_currEmotion = EMOTION_STARTUP_1_LOGO;
    m_nextEmotion = m_currEmotion;
}

ApplicationController::~ApplicationController() {

}

EmotionDisplay* ApplicationController::emotion()
{
    return m_emotionDisplay;
}

void ApplicationController::loop() {
#ifdef DEBUG_APP
    this->printf("APP Timer[%d] m_machineState[%d]\r\n",m_appTimer,m_emotionMode);
#endif
    switch (m_emotionMode) {
    case EMOTION_AUTO: {
        loopAutoMode();
    }
        break;
    case EMOTION_TEST_BOT: {
        loopTestBotMode();
    }
        break;
    case EMOTION_TEST_DISPLAY: {
        loopTestDisplayMode();
    }
        break;
    }
}

void ApplicationController::loopAutoMode() {
    if(m_currEmotion != m_nextEmotion) {
        m_currEmotion =  m_nextEmotion;
    }
    switch (m_currEmotion) {
    case EMOTION_STARTUP_1_LOGO: {
        if(emotionTask() == EMOTION_TASK_DONE) {
            this->printf("Starup done\r\n");
            setEmotion(EMOTION_NORMAL_1_THICK_EYES);
        }
    }
        break;
    case EMOTION_NORMAL_1_THICK_EYES: {
        if(emotionTask() == EMOTION_TASK_DONE) {
            this->printf("Wakeup open eyes done\r\n");
            setEmotion(EMOTION_NORMAL_2_THIN_EYES);
        }
    }
        break;
    case EMOTION_NORMAL_2_THIN_EYES: {
        if(emotionTask() == EMOTION_TASK_DONE) {
            this->printf("Wakeup look left done\r\n");
            setEmotion(EMOTION_NORMAL_1_THICK_EYES);
        }
    }
        break;
    case EMOTION_HAPPY_1_SMILE: {
        if(emotionTask() == EMOTION_TASK_DONE) {
            setEmotion(EMOTION_HAPPY_2_NOMAL_LAUGH);
        }
    }
        break;
    case EMOTION_HAPPY_2_NOMAL_LAUGH: {
        if(emotionTask() == EMOTION_TASK_DONE) {
            setEmotion(EMOTION_HAPPY_3_EXTREME_LAUGH);
        }
    }
        break;
    case EMOTION_HAPPY_3_EXTREME_LAUGH: {
        if(emotionTask() == EMOTION_TASK_DONE) {
            setEmotion(EMOTION_HAPPY_1_SMILE);
        }
    }
        break;
    case EMOTION_ANGRY_1_SHOW_EYES: {
        if(emotionTask() == EMOTION_TASK_DONE) {
            setEmotion(EMOTION_ANGRY_2_SHOW_TEETH);
        }
    }
        break;
    case EMOTION_ANGRY_2_SHOW_TEETH: {
        if(emotionTask() == EMOTION_TASK_DONE) {
            setEmotion(EMOTION_ANGRY_3_FIRE_GUN);
        }
    }
        break;
    case EMOTION_ANGRY_3_FIRE_GUN: {
        if(emotionTask() == EMOTION_TASK_DONE) {
            setEmotion(EMOTION_ANGRY_1_SHOW_EYES);
        }
    }
        break;
    case EMOTION_UPSET_1_SHOW_EYES: {
        if(emotionTask() == EMOTION_TASK_DONE) {
            setEmotion(EMOTION_UPSET_2_SHOW_MOUTH);
        }
    }
        break;
    case EMOTION_UPSET_2_SHOW_MOUTH: {
        if(emotionTask() == EMOTION_TASK_DONE) {
            setEmotion(EMOTION_UPSET_3_CRY);
        }
    }
        break;
    case EMOTION_UPSET_3_CRY: {
        if(emotionTask() == EMOTION_TASK_DONE) {
            setEmotion(EMOTION_UPSET_1_SHOW_EYES);
        }
    }
        break;
    case MAX_EMOTION: {
        // Implement delay logic if needed
    }
        break;
    }
}

void ApplicationController::loopTestDisplayMode() {
    if(emotionTask() == EMOTION_TASK_DONE)
        setEmotion(m_currEmotion, false);
}

void ApplicationController::loopTestBotMode() {

}

EMOTION_STATE ApplicationController::emotionTask() {
    bool allTaskDone = false;
    allTaskDone =
    m_emotionDisplay->currentState() == DISPLAY_DONE;
    if(m_enableMotor) {
        allTaskDone &=
        m_motionList[MOTOR_HEAD]->currentState() == MOTION_DONE &&
        m_motionList[MOTOR_BODY]->currentState() == MOTION_DONE &&
        m_motionList[MOTOR_ARM_LEFT]->currentState() == MOTION_DONE &&
        m_motionList[MOTOR_ARM_RIGHT]->currentState() == MOTION_DONE;
    }
    return allTaskDone ? EMOTION_TASK_DONE : EMOTION_TASK_PENDING;
}

EMOTION ApplicationController::currentEmotion() {
    return m_currEmotion;
}

void ApplicationController::setEmotion(EMOTION emotion, bool enableMotor) {
//    if(m_currentEmotion != emotion)
    {
        m_nextEmotion = emotion;
        m_enableMotor = enableMotor;
        m_emotionDisplay->setEmotionTarget(emotion);
//        if(enableMotor) {
//            m_motionList[MOTOR_HEAD]->setTarget(m_emotionList[emotion].headAngle, m_emotionList[emotion].headSpeed);
//            m_motionList[MOTOR_BODY]->setTarget(m_emotionList[emotion].bodyAngle, m_emotionList[emotion].headSpeed);
//            m_motionList[MOTOR_ARM_LEFT]->setTarget(m_emotionList[emotion].leftArmAngle, m_emotionList[emotion].leftArmSpeed);
//            m_motionList[MOTOR_ARM_RIGHT]->setTarget(m_emotionList[emotion].rightArmAngle, m_emotionList[emotion].rightArmSpeed);
//        }
//#ifdef DEBUG_COMMAND
        this->printf("%s mode[%d] Emotion[%d]\r\n",
                     __FUNCTION__,m_emotionMode,m_nextEmotion);
//#endif
    }
}

void ApplicationController::setEmotionMode(EMOTION_MODE newMode)
{
    if(m_emotionMode != newMode) {
        m_emotionMode = newMode;
    }
}

int ApplicationController::getScreenWidth()
{
    return m_emotionDisplay->getScreenWidth();
}

void ApplicationController::shockDetected(IMU imuID,float totalG)
{
    if(imuID == IMU_HEAD) {
        setEmotion(EMOTION_UPSET_1_SHOW_EYES);
    }
}

void ApplicationController::petDetected(TOUCH touchID, int elapseTime)
{
    if(touchID == TOUCH_HEAD) {
        setEmotion(EMOTION_HAPPY_1_SMILE);
    }
}

int ApplicationController::getScreenHeight()
{
    return m_emotionDisplay->getScreenHeight();
}

unsigned char* ApplicationController::getScreenData()
{
    return m_emotionDisplay->getScreenData();
}

float ApplicationController::currentAngle(MOTOR motorID)
{
    return m_motionList[motorID]->currentAngle();
}

void ApplicationController::executeTimeLoop() {
    m_appTimer++;
}
void ApplicationController::executeMotionLoop()
{
    m_motionList[MOTOR_HEAD]->motionMainFuntion();
    m_motionList[MOTOR_BODY]->motionMainFuntion();
    m_motionList[MOTOR_ARM_LEFT]->motionMainFuntion();
    m_motionList[MOTOR_ARM_RIGHT]->motionMainFuntion();
}

void ApplicationController::executeAudioLoop()
{
    m_audioPlayer->audioPlayerMainFuntion();
}

void ApplicationController::executeOledLoop()
{
    m_emotionDisplay->displayMainFuntion();
}

void ApplicationController::executeInputLoop()
{
    for(int touchID = 0; touchID < MAX_TOUCH; touchID++) {
        m_touchList[touchID]->checkState();
    }

    for(int imuID = 0; imuID < MAX_IMU; imuID++) {
        m_imuList[imuID]->checkState();
    }
}

bool ApplicationController::playAudio(const char* filePath) {
    return m_audioPlayer ? m_audioPlayer->play(filePath) : false;
}

void ApplicationController::stopAudio() {
    if (m_audioPlayer) m_audioPlayer->stop();
}

bool ApplicationController::isAudioPlaying() const {
    return m_audioPlayer ? m_audioPlayer->isPlaying() : false;
}
