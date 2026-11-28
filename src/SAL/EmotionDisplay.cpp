#include "ApplicationController.h"
#include "EmotionDisplay.h"
#include "LCDLibrary.h"

#define DISPLAY_WIDTH 128
#define DISPLAY_HEIGHT 64
#define EYE_WITH 40
#define EYE_HEIGHT 40
#define EYE_RADIUS 6
#define EYE_LEFT_CENTER_X 34
#define EYE_LEFT_CENTER_Y 32
#define EYE_RIGHT_CENTER_X 94
#define EYE_RIGHT_CENTER_Y 32
#define EYE_SPACE_X 60
#define EYE_OPEN_TIME 40
#define EYE_BLINK_TIME 5
#define MOUTH_HEIGHT 30
#define MOUTH_WIDTH 60
#define MOUTH_CENTER_X DISPLAY_WIDTH/2;
#define MOUTH_CENTER_Y DISPLAY_HEIGHT*5/8

EmotionDisplay::EmotionDisplay(ApplicationController* app, int width, int height):
    m_width(width),
    m_height(height),
    m_app(app)
{
    m_lcd = new LCDLibrary(m_frameData, 128, 64);
    m_emotion = EMOTION_STARTUP_1_LOGO;
    m_animTime = 0;
    m_emotionCurr.params[EYE_LEFT_X] = EYE_LEFT_CENTER_X;
    m_emotionCurr.params[EYE_LEFT_Y] = EYE_LEFT_CENTER_Y;
    m_emotionCurr.params[EYE_LEFT_W] = EYE_WITH;
    m_emotionCurr.params[EYE_LEFT_H] = EYE_HEIGHT;
    m_emotionCurr.params[EYE_LEFT_LID_Y] = EYE_HEIGHT/2;
    m_emotionCurr.params[EYE_LEFT_LID_ANGLE] = 30;
    m_emotionCurr.params[EYE_RIGHT_X] = EYE_RIGHT_CENTER_X;
    m_emotionCurr.params[EYE_RIGHT_Y] = EYE_RIGHT_CENTER_Y;
    m_emotionCurr.params[EYE_RIGHT_W] = EYE_WITH;
    m_emotionCurr.params[EYE_RIGHT_H] = EYE_HEIGHT;
    m_emotionCurr.params[EYE_RIGHT_LID_Y] = 0;
    m_emotionCurr.params[EYE_RIGHT_LID_ANGLE] = 30;
    m_emotionCurr.params[MOUTH_X] = MOUTH_CENTER_X;
    m_emotionCurr.params[MOUTH_Y] = MOUTH_CENTER_Y;
    m_emotionCurr.params[MOUTH_W] = MOUTH_WIDTH;
    m_emotionCurr.params[MOUTH_H] = MOUTH_HEIGHT;
    for(int i=0; i< MAX_FACE_PARAM; i++) {
        m_emotionTarget.params[i] = m_emotionCurr.params[i];
        m_emotionCurr.dParam[i] = 0;
    }
}

void EmotionDisplay::setEmotionTarget(EMOTION emotion, int animTime)
{
    m_displayState = DISPLAY_INIT;
    m_emotion = emotion;
    m_animTime = animTime;
    switch (m_emotion) {
    case EMOTION_STARTUP_1_LOGO: {
        m_animState = INIT_STARTUP;
    }
        break;
    case EMOTION_NORMAL_1_THICK_EYES: {
        m_animState = INIT_NORMAL_EYE;
    }
        break;
    case EMOTION_NORMAL_2_THIN_EYES: {
        m_animState = INIT_THIN_EYE;
    }
        break;
    case EMOTION_HAPPY_1_SMILE: {
        m_animState = INIT_HAPPY_SMILE;
    }
        break;
    case EMOTION_HAPPY_2_NOMAL_LAUGH: {
        m_animState = INIT_HAPPY_LAUGH;
    }
        break;
    case EMOTION_HAPPY_3_EXTREME_LAUGH: {
        m_animState = INIT_HAPPY_EX_LAUGH;
    }
        break;
    case EMOTION_ANGRY_1_SHOW_EYES: {
        m_animState = INIT_ANGRY_EYES;
    }
        break;
    case EMOTION_ANGRY_2_SHOW_TEETH: {
        m_animState = INIT_ANGRY_TEETH;
    }
        break;
    case EMOTION_ANGRY_3_FIRE_GUN: {
        m_animState = INIT_ANGRY_FIREGUN;
    }
        break;
    case EMOTION_UPSET_1_SHOW_EYES: {
        m_animState = INIT_UPSET_EYE;
    }
        break;
    case EMOTION_UPSET_2_SHOW_MOUTH: {
        m_animState = INIT_UPSET_MOUTH;
    }
        break;
    case EMOTION_UPSET_3_CRY: {
        m_animState = INIT_UPSET_CRY;
    }
        break;
    }
}

void EmotionDisplay::setState(DISPLAY_STATE state)
{
    m_displayState = state;
}

void EmotionDisplay::setFaceParam(FACE_PARAM param, int value)
{
    m_emotionCurr.params[param] = value;
}

int EmotionDisplay::getScreenWidth()
{
    return m_width;
}

int EmotionDisplay::getScreenHeight()
{
    return m_height;
}

unsigned char* EmotionDisplay::getScreenData()
{
    return m_frameData;
}

DISPLAY_STATE EmotionDisplay::currentState()
{
    return m_displayState;
}

void EmotionDisplay::initEmotionTarget(FACE_PARAM param)
{   
    m_animFrameIndex = 0;
    if(param == MAX_FACE_PARAM) {
        for(int i=0; i< MAX_FACE_PARAM; i++)
        {
            m_emotionCurr.dParam[i] = m_emotionTarget.params[i] > m_emotionCurr.params[i] ? 1:
                                        (m_emotionTarget.params[i] == m_emotionCurr.params[i]?0:-1);
#ifdef DEBUG_EMOTION
            m_app->printf("Init[%d] x[%d]/[%d] d[%d] ai[%d]\r\n",i,
                          m_emotionCurr.params[i],
                          m_emotionTarget.params[i],
                          m_emotionCurr.dParam[i],
                          m_animFrameIndex);
#endif
        }
    } else {
        m_emotionCurr.dParam[param] = m_emotionTarget.params[param] > m_emotionCurr.params[param] ? 1:
                                    (m_emotionTarget.params[param] == m_emotionCurr.params[param]?0:-1);
#ifdef DEBUG_EMOTION
        m_app->printf("Init[%d] x[%d]/[%d] d[%d] ai[%d]\r\n",param,
                      m_emotionCurr.params[param],
                      m_emotionTarget.params[param],
                      m_emotionCurr.dParam[param],
                      m_animFrameIndex);
#endif
    }
}

void EmotionDisplay::updateEmotionPos(FACE_PARAM param)
{
    m_animFrameIndex++;
    if(param == MAX_FACE_PARAM) {
        for(int i=0; i< MAX_FACE_PARAM; i++)
        {
            m_emotionCurr.params[i] += m_emotionCurr.dParam[i];
#ifdef DEBUG_EMOTION
            m_app->printf("Update all[%d] x[%d]/[%d] d[%d] ai[%d]\r\n",i,
                          m_emotionCurr.params[i],
                          m_emotionTarget.params[i],
                          m_emotionCurr.dParam[i],
                          m_animFrameIndex);
#endif
        }
    } else {
        m_emotionCurr.params[param] += m_emotionCurr.dParam[param];
#ifdef DEBUG_EMOTION
        m_app->printf("Update[%d] x[%d]/[%d] d[%d] ai[%d]\r\n",param,
                      m_emotionCurr.params[param],
                      m_emotionTarget.params[param],
                      m_emotionCurr.dParam[param],
                      m_animFrameIndex);
#endif
    }
}

bool EmotionDisplay::isEmotionReachTarget(FACE_PARAM param)
{
    bool isAllMotionDone = true;
    if(param == MAX_FACE_PARAM) {
        for(int i=0; i< MAX_FACE_PARAM; i++)
        {
            if(m_emotionCurr.params[i] * m_emotionCurr.dParam[i] <
                    m_emotionTarget.params[i] * m_emotionCurr.dParam[i]) {
                isAllMotionDone = false;
                break;
            }
        }
    } else {
        if(m_emotionCurr.params[param] * m_emotionCurr.dParam[param] <
                m_emotionTarget.params[param] * m_emotionCurr.dParam[param]) {
            isAllMotionDone = false;
        }
    }
    return isAllMotionDone;
}

void EmotionDisplay::displayMainFuntion()
{
    switch (m_emotion) {
    case EMOTION_STARTUP_1_LOGO: {
        emotionShowLogoLoop();
    }
        break;
    case EMOTION_NORMAL_1_THICK_EYES: {
        emotionNormalThickEyes();
    }
        break;
    case EMOTION_NORMAL_2_THIN_EYES: {
        emotionNormalThinEyes();
    }
        break;
    case EMOTION_HAPPY_1_SMILE: {
        emotionHappySmile();
    }
        break;
    case EMOTION_HAPPY_2_NOMAL_LAUGH: {
        emotionHappyNormalLaugh();
    }
        break;
    case EMOTION_HAPPY_3_EXTREME_LAUGH: {
        emotionHappyExtremeLaugh();
    }
        break;
    case EMOTION_ANGRY_1_SHOW_EYES: {
        emotionAngryShowEyes();
    }
        break;
    case EMOTION_ANGRY_2_SHOW_TEETH: {
        emotionAngryShowTeeth();
    }
        break;
    case EMOTION_ANGRY_3_FIRE_GUN: {
        emotionAngryFireGun();
    }
        break;
    case EMOTION_UPSET_1_SHOW_EYES: {
        emotionUpsetShowEyes();
    }
        break;
    case EMOTION_UPSET_2_SHOW_MOUTH: {
        emotionUpsetShowMouth();
    }
        break;
    case EMOTION_UPSET_3_CRY: {
        emotionUpsetCry();
    }
        break;
    }
}

void EmotionDisplay::emotionShowLogoLoop()
{
    if(m_animFrameIndex == 0) {
        m_lcd->clearBuffer();
    } else if(m_animFrameIndex <= m_width - 20) {
        m_lcd->drawLine(10,10,
                             m_animFrameIndex + 10,10,2);
        m_lcd->drawLine(m_width - m_animFrameIndex - 10,m_height - 10,
                             m_width - 10,m_height - 10,2);

    } else if(m_animFrameIndex <= m_width + m_height - 40){
        int index = m_animFrameIndex - (m_width - 20);
        m_lcd->drawLine(m_width - 10,10,
                             m_width - 10,10 + index,2);
        m_lcd->drawLine(10,m_height - 10 - index,
                             10,m_height - 10,2);
    }
    m_animFrameIndex ++;
    if(m_animFrameIndex > m_width + m_height - 40) {
        m_animFrameIndex = 0;
        m_displayState = DISPLAY_DONE;
    }
}

void EmotionDisplay::emotionNormalThickEyes()
{
#ifdef DEBUG_EMOTION
    m_app->printf("emotionNormalThickEyes [%d] m_animState[%d]\r\n",
                  m_animFrameIndex,m_animState);
#endif
    switch(m_animState) {
    case INIT_NORMAL_EYE: {
        m_emotionCurr.params[EYE_LEFT_X] = EYE_LEFT_CENTER_X;
        m_emotionCurr.params[EYE_LEFT_Y] = EYE_LEFT_CENTER_Y;
        m_emotionCurr.params[EYE_LEFT_W] = EYE_WITH;
        m_emotionCurr.params[EYE_LEFT_H] = EYE_HEIGHT;
        m_emotionCurr.params[EYE_RIGHT_X] = EYE_RIGHT_CENTER_X;
        m_emotionCurr.params[EYE_RIGHT_Y] = EYE_RIGHT_CENTER_Y;
        m_emotionCurr.params[EYE_RIGHT_W] = EYE_WITH;
        m_emotionCurr.params[EYE_RIGHT_H] = EYE_HEIGHT;
        m_animState = SHOW_NORMAL_EYE;
        m_animFrameIndex = 0;
    }
        break;
    case SHOW_NORMAL_EYE: {
        if(m_animFrameIndex >= 30) {
            m_animState = INIT_LOOK_LEFT;
        }
    }
        break;
    case INIT_LOOK_LEFT: {
        m_emotionTarget.params[EYE_LEFT_X] = EYE_LEFT_CENTER_X + 10;
        m_emotionTarget.params[EYE_RIGHT_X] = EYE_RIGHT_CENTER_X + 10;
        initEmotionTarget(EYE_LEFT_X);
        initEmotionTarget(EYE_RIGHT_X);
        m_animState = SHOW_LOOK_LEFT;
    }
        break;
    case SHOW_LOOK_LEFT: {
        bool allMotionDone = true;
        if(!isEmotionReachTarget(EYE_LEFT_X)) {
            updateEmotionPos(EYE_LEFT_X);
            allMotionDone = false;
        }
        if(!isEmotionReachTarget(EYE_RIGHT_X)) {
            updateEmotionPos(EYE_RIGHT_X);
            allMotionDone = false;
        }
        if(allMotionDone) {
            m_animState = INIT_LOOK_RIGHT;
        }
    }
        break;
    case INIT_LOOK_RIGHT: {
        m_emotionTarget.params[EYE_LEFT_X] = EYE_LEFT_CENTER_X - 10;
        m_emotionTarget.params[EYE_RIGHT_X] = EYE_RIGHT_CENTER_X - 10;
        initEmotionTarget(EYE_LEFT_X);
        initEmotionTarget(EYE_RIGHT_X);
        m_animState = SHOW_LOOK_RIGHT;
    }
        break;
    case SHOW_LOOK_RIGHT: {
        bool allMotionDone = true;
        if(!isEmotionReachTarget(EYE_LEFT_X)) {
            updateEmotionPos(EYE_LEFT_X);
            allMotionDone = false;
        }
        if(!isEmotionReachTarget(EYE_RIGHT_X)) {
            updateEmotionPos(EYE_RIGHT_X);
            allMotionDone = false;
        }
        if(allMotionDone) {
            m_animState = INIT_NOMAL_RETURN;
        }
    }
        break;
    case INIT_NOMAL_RETURN: {
        m_emotionTarget.params[EYE_LEFT_X] = EYE_LEFT_CENTER_X;
        m_emotionTarget.params[EYE_RIGHT_X] = EYE_RIGHT_CENTER_X;
        initEmotionTarget(EYE_LEFT_X);
        initEmotionTarget(EYE_RIGHT_X);
        m_animState = SHOW_NOMAL_RETURN;
    }
        break;
    case SHOW_NOMAL_RETURN: {
        bool allMotionDone = true;
        if(!isEmotionReachTarget(EYE_LEFT_X)) {
            updateEmotionPos(EYE_LEFT_X);
            allMotionDone = false;
        }
        if(!isEmotionReachTarget(EYE_RIGHT_X)) {
            updateEmotionPos(EYE_RIGHT_X);
            allMotionDone = false;
        }
        if(allMotionDone) {
            m_animState = INIT_NORMAL_EYE;
        }
    }
        break;
    }
    m_lcd->clearBuffer();
    // left eye
    m_lcd->setDrawColor(1);
    m_lcd->drawFilledEllipse(m_emotionCurr.params[EYE_LEFT_X],
                             m_emotionCurr.params[EYE_LEFT_Y],
                             m_emotionCurr.params[EYE_LEFT_W] / 2, m_emotionCurr.params[EYE_LEFT_H] / 2);
    // right eye
    m_lcd->setDrawColor(1);
    m_lcd->drawFilledEllipse(m_emotionCurr.params[EYE_RIGHT_X],
                             m_emotionCurr.params[EYE_RIGHT_Y],
                             m_emotionCurr.params[EYE_RIGHT_W] / 2, m_emotionCurr.params[EYE_RIGHT_H] / 2);
    m_animFrameIndex++;
}

void EmotionDisplay::emotionNormalThinEyes()
{
    switch(m_animState) {
    case INIT_THIN_EYE: {
        m_emotionCurr.params[EYE_LEFT_X] = EYE_LEFT_CENTER_X;
        m_emotionCurr.params[EYE_LEFT_Y] = EYE_LEFT_CENTER_Y;
        m_emotionCurr.params[EYE_LEFT_W] = EYE_WITH/2;
        m_emotionCurr.params[EYE_LEFT_H] = EYE_HEIGHT;
        m_emotionCurr.params[EYE_RIGHT_X] = EYE_RIGHT_CENTER_X;
        m_emotionCurr.params[EYE_RIGHT_Y] = EYE_RIGHT_CENTER_Y;
        m_emotionCurr.params[EYE_RIGHT_W] = EYE_WITH/2;
        m_emotionCurr.params[EYE_RIGHT_H] = EYE_HEIGHT;
        m_animState = SHOW_THIN_EYE;
        m_animFrameIndex = 0;
    }
        break;
    case SHOW_THIN_EYE: {
        if(m_animFrameIndex == 30) {
            m_animState = INIT_THIN_EYE_BLINK;
        }
    }
        break;
    case INIT_THIN_EYE_BLINK: {
        m_emotionTarget.params[EYE_LEFT_H] = 4;
        m_emotionTarget.params[EYE_RIGHT_H] = 4;
        initEmotionTarget(EYE_LEFT_H);
        initEmotionTarget(EYE_RIGHT_H);
        m_animState = SHOW_THIN_EYE_BLINK;
    }
        break;
    case SHOW_THIN_EYE_BLINK: {
        bool allMotionDone = true;
        if(!isEmotionReachTarget(EYE_LEFT_H)) {
            updateEmotionPos(EYE_LEFT_H);
            allMotionDone = false;
        }
        if(!isEmotionReachTarget(EYE_RIGHT_H)) {
            updateEmotionPos(EYE_RIGHT_H);
            allMotionDone = false;
        }
        if(allMotionDone) {
            m_animState = INIT_THIN_RETURN;
        }
    }
        break;
    case INIT_THIN_RETURN: {
        m_emotionTarget.params[EYE_LEFT_H] = EYE_HEIGHT;
        m_emotionTarget.params[EYE_RIGHT_H] = EYE_HEIGHT;
        initEmotionTarget(EYE_LEFT_H);
        initEmotionTarget(EYE_RIGHT_H);
        m_animState = SHOW_THIN_RETURN;
    }
        break;
    case SHOW_THIN_RETURN: {
        bool allMotionDone = true;
        if(!isEmotionReachTarget(EYE_LEFT_H)) {
            updateEmotionPos(EYE_LEFT_H);
            allMotionDone = false;
        }
        if(!isEmotionReachTarget(EYE_RIGHT_H)) {
            updateEmotionPos(EYE_RIGHT_H);
            allMotionDone = false;
        }
        if(allMotionDone) {
            m_animState = INIT_THIN_EYE;
        }
    }
        break;
    }
    m_lcd->clearBuffer();
    // left eye
    m_lcd->setDrawColor(1);
    m_lcd->drawFilledEllipse(m_emotionCurr.params[EYE_LEFT_X],
                             m_emotionCurr.params[EYE_LEFT_Y],
                             m_emotionCurr.params[EYE_LEFT_W] / 2, m_emotionCurr.params[EYE_LEFT_H] / 2);
    // right eye
    m_lcd->setDrawColor(1);
    m_lcd->drawFilledEllipse(m_emotionCurr.params[EYE_RIGHT_X],
                             m_emotionCurr.params[EYE_RIGHT_Y],
                             m_emotionCurr.params[EYE_RIGHT_W] / 2, m_emotionCurr.params[EYE_RIGHT_H] / 2);
    m_animFrameIndex++;
}

void EmotionDisplay::emotionHappySmile()
{
    switch(m_animState) {
    case INIT_HAPPY_SMILE: {
        m_emotionCurr.params[EYE_LEFT_X] = EYE_LEFT_CENTER_X;
        m_emotionCurr.params[EYE_LEFT_Y] = EYE_LEFT_CENTER_Y;
        m_emotionCurr.params[EYE_LEFT_W] = EYE_WITH;
        m_emotionCurr.params[EYE_LEFT_H] = EYE_HEIGHT;
        m_emotionCurr.params[EYE_RIGHT_X] = EYE_RIGHT_CENTER_X;
        m_emotionCurr.params[EYE_RIGHT_Y] = EYE_RIGHT_CENTER_Y;
        m_emotionCurr.params[EYE_RIGHT_W] = EYE_WITH;
        m_emotionCurr.params[EYE_RIGHT_H] = EYE_HEIGHT;
        m_animState = SHOW_THIN_EYE;
        m_animFrameIndex = 0;
    }
        break;
    case SHOW_HAPPY_SMILE: {
        if(m_animFrameIndex == 30) {
            m_animState = INIT_THIN_EYE_BLINK;
        }
    }
        break;
    }
    m_lcd->clearBuffer();
    // left eye
    m_lcd->setDrawColor(1);
    m_lcd->drawFilledEllipse(m_emotionCurr.params[EYE_LEFT_X],
                             m_emotionCurr.params[EYE_LEFT_Y],
                             m_emotionCurr.params[EYE_LEFT_W]/2, m_emotionCurr.params[EYE_LEFT_H]/2);
    m_lcd->setDrawColor(0);
    m_lcd->drawFilledEllipse(m_emotionCurr.params[EYE_LEFT_X],
                             m_emotionCurr.params[EYE_LEFT_Y]+10,
                             m_emotionCurr.params[EYE_LEFT_W]/2, m_emotionCurr.params[EYE_LEFT_H]/2);
    // right eye
    m_lcd->setDrawColor(1);
    m_lcd->drawFilledEllipse(m_emotionCurr.params[EYE_RIGHT_X],
                             m_emotionCurr.params[EYE_RIGHT_Y],
                             m_emotionCurr.params[EYE_RIGHT_W]/2, m_emotionCurr.params[EYE_RIGHT_H]/2);
    m_lcd->setDrawColor(0);
    m_lcd->drawFilledEllipse(m_emotionCurr.params[EYE_RIGHT_X],
                             m_emotionCurr.params[EYE_RIGHT_Y]+10,
                             m_emotionCurr.params[EYE_RIGHT_W]/2, m_emotionCurr.params[EYE_RIGHT_H]/2);
    m_animFrameIndex++;
}

void EmotionDisplay::emotionHappyNormalLaugh()
{
    switch(m_animState) {
    case INIT_HAPPY_LAUGH: {
        m_emotionCurr.params[EYE_LEFT_X] = EYE_LEFT_CENTER_X;
        m_emotionCurr.params[EYE_LEFT_Y] = EYE_LEFT_CENTER_Y/2;
        m_emotionCurr.params[EYE_LEFT_W] = EYE_WITH/2;
        m_emotionCurr.params[EYE_LEFT_H] = EYE_HEIGHT/2;
        m_emotionCurr.params[EYE_RIGHT_X] = EYE_RIGHT_CENTER_X;
        m_emotionCurr.params[EYE_RIGHT_Y] = EYE_RIGHT_CENTER_Y/2;
        m_emotionCurr.params[EYE_RIGHT_W] = EYE_WITH/2;
        m_emotionCurr.params[EYE_RIGHT_H] = EYE_HEIGHT/2;
        m_animState = SHOW_HAPPY_LAUGH;
        m_animFrameIndex = 0;
    }
        break;
    case SHOW_HAPPY_LAUGH: {
        m_emotionCurr.params[EYE_LEFT_H] = EYE_HEIGHT*3/8 +
                sin((float)m_animFrameIndex/10.0f*M_PI)*EYE_HEIGHT/8;
        m_emotionCurr.params[EYE_RIGHT_H] = EYE_HEIGHT*3/8 +
                sin((float)m_animFrameIndex/10.0f*M_PI)*EYE_HEIGHT/8;
        m_emotionCurr.params[MOUTH_H] = MOUTH_HEIGHT*3/4 +
                sin((float)m_animFrameIndex/10.0f*M_PI)*MOUTH_HEIGHT/4;
        m_emotionCurr.params[MOUTH_Y] = MOUTH_CENTER_Y +
                sin((float)m_animFrameIndex/30.0f*M_PI)*1;
    }
        break;
    }
    m_lcd->clearBuffer();
    // mouth
    m_lcd->setDrawColor(1);
    m_lcd->drawFilledEllipse(m_emotionCurr.params[MOUTH_X],
                             m_emotionCurr.params[MOUTH_Y],
                             m_emotionCurr.params[MOUTH_W]/2, m_emotionCurr.params[MOUTH_H]/2);
    m_lcd->setDrawColor(0);
    m_lcd->drawFilledEllipse(m_emotionCurr.params[MOUTH_X],
                             m_emotionCurr.params[MOUTH_Y]-m_emotionCurr.params[MOUTH_H]/2-5,
                             m_emotionCurr.params[MOUTH_W]/2, m_emotionCurr.params[MOUTH_H]/2);

    // left eye
    m_lcd->setDrawColor(1);
    m_lcd->drawLine(m_emotionCurr.params[EYE_LEFT_X],
                             m_emotionCurr.params[EYE_LEFT_Y]-m_emotionCurr.params[EYE_LEFT_H]/2,
                    m_emotionCurr.params[EYE_LEFT_X]+m_emotionCurr.params[EYE_LEFT_W]/2,
                                                 m_emotionCurr.params[EYE_LEFT_Y]);
    m_lcd->drawLine(m_emotionCurr.params[EYE_LEFT_X]-m_emotionCurr.params[EYE_LEFT_W]/3,
                             m_emotionCurr.params[EYE_LEFT_Y]+m_emotionCurr.params[EYE_LEFT_H]/2,
                    m_emotionCurr.params[EYE_LEFT_X]+m_emotionCurr.params[EYE_LEFT_W]/2,
                                                 m_emotionCurr.params[EYE_LEFT_Y]);
    // right eye
    m_lcd->setDrawColor(1);
    m_lcd->drawLine(m_emotionCurr.params[EYE_RIGHT_X],
                             m_emotionCurr.params[EYE_RIGHT_Y]-m_emotionCurr.params[EYE_RIGHT_H]/2,
                    m_emotionCurr.params[EYE_RIGHT_X]-m_emotionCurr.params[EYE_RIGHT_W]/2,
                                                 m_emotionCurr.params[EYE_RIGHT_Y]);
    m_lcd->drawLine(m_emotionCurr.params[EYE_RIGHT_X]+m_emotionCurr.params[EYE_RIGHT_W]/3,
                             m_emotionCurr.params[EYE_RIGHT_Y]+m_emotionCurr.params[EYE_RIGHT_H]/2,
                    m_emotionCurr.params[EYE_RIGHT_X]-m_emotionCurr.params[EYE_RIGHT_W]/2,
                                                 m_emotionCurr.params[EYE_RIGHT_Y]);
    m_animFrameIndex++;
}

void EmotionDisplay::emotionHappyExtremeLaugh()
{

}

void EmotionDisplay::emotionAngryShowEyes()
{

}

void EmotionDisplay::emotionAngryShowTeeth()
{

}

void EmotionDisplay::emotionAngryFireGun()
{

}

void EmotionDisplay::emotionUpsetShowEyes()
{

}

void EmotionDisplay::emotionUpsetShowMouth()
{

}

void EmotionDisplay::emotionUpsetCry()
{

}


//void EmotionDisplay::drawEmotion()
//{
//    m_lcd->clearBuffer();
//    switch (m_emotionCurr.emotion) {
//    case EMOTION_START_UP:
//    case EMOTION_WAKEUP_OPEN_EYES:
//    case EMOTION_WAKEUP_LOOK_LEFT:
//    case EMOTION_WAKEUP_LOOK_RIGHT:
//    case EMOTION_WAKEUP_YAWN:
//    case EMOTION_IDLE: {
//        // left eye
//        m_lcd->setDrawColor(1);
//        m_lcd->drawFilledEllipse(m_emotionCurr.params[EYE_LEFT_X],
//                                 m_emotionCurr.params[EYE_LEFT_Y],
//                                 m_emotionCurr.params[EYE_LEFT_W] / 2, m_emotionCurr.params[EYE_LEFT_H] / 2);
//        // right eye
//        m_lcd->setDrawColor(1);
//        m_lcd->drawFilledEllipse(m_emotionCurr.params[EYE_RIGHT_X],
//                                 m_emotionCurr.params[EYE_RIGHT_Y],
//                                 m_emotionCurr.params[EYE_RIGHT_W] / 2, m_emotionCurr.params[EYE_RIGHT_H] / 2);
//    }
//        break;
//    case EMOTION_HAPPY: {
//        // left eye
//        m_lcd->setDrawColor(1);
//        m_lcd->drawArc(m_emotionCurr.params[EYE_LEFT_X],
//                                 m_emotionCurr.params[EYE_LEFT_Y] + m_emotionCurr.params[EYE_LEFT_W],
//                                 20,150,30);
//        // right eye
//        m_lcd->setDrawColor(1);
//        m_lcd->drawArc(m_emotionCurr.params[EYE_RIGHT_X],
//                                 m_emotionCurr.params[EYE_RIGHT_Y] + m_emotionCurr.params[EYE_RIGHT_W],
//                                 20,150,30);

//        // mouth
//        m_lcd->setDrawColor(1);
//        m_lcd->drawFilledEllipse(m_emotionCurr.params[MOUTH_X],
//                                 m_emotionCurr.params[MOUTH_Y],
//                                 m_emotionCurr.params[MOUTH_W]/2,
//                                 m_emotionCurr.params[MOUTH_H]/2);

//        m_lcd->setDrawColor(0);
//        m_lcd->drawFilledEllipse(m_emotionCurr.params[MOUTH_X],
//                                 m_emotionCurr.params[MOUTH_Y]
//                                    - m_emotionCurr.params[MOUTH_H]/2
//                                    - m_emotionCurr.params[MOUTH_H]/10,
//                                 m_emotionCurr.params[MOUTH_W]/2,
//                                 m_emotionCurr.params[MOUTH_H]/2);
//    }
//        break;
//    case EMOTION_ANGRY: {
//        // left eye
//        {
//            m_lcd->setDrawColor(1);
//            m_lcd->drawFilledEllipse(m_emotionCurr.params[EYE_LEFT_X],
//                                     m_emotionCurr.params[EYE_LEFT_Y],
//                                     m_emotionCurr.params[EYE_LEFT_W] / 2, m_emotionCurr.params[EYE_LEFT_H] / 2);
//            // Left eye brow cut at top (rectangle from top triangle vertices)
//            int absLidAngle = abs(m_emotionCurr.params[EYE_LEFT_LID_ANGLE]);
//            int distanceLidToBrowCutBottom = (int)((double)(m_emotionCurr.params[EYE_LEFT_W] / 2) *
//                                                   tan(M_PI / 180.0f * absLidAngle));
//            m_lcd->drawBox(m_emotionCurr.params[EYE_LEFT_X] - m_emotionCurr.params[EYE_LEFT_W]/2,
//                           m_emotionCurr.params[EYE_LEFT_Y] - m_emotionCurr.params[EYE_LEFT_H]/2,
//                           m_emotionCurr.params[EYE_LEFT_W],
//                           m_emotionCurr.params[EYE_LEFT_LID_Y]-
//                                distanceLidToBrowCutBottom);
//            // Left eye brow cut (slants down toward the nose)
//            m_lcd->drawTriangle(m_emotionCurr.params[EYE_LEFT_X] - m_emotionCurr.params[EYE_LEFT_W]/2,
//                                    m_emotionCurr.params[EYE_LEFT_Y] - m_emotionCurr.params[EYE_LEFT_H]/2 +
//                                    m_emotionCurr.params[EYE_LEFT_LID_Y] - distanceLidToBrowCutBottom,   // top-left
//                                m_emotionCurr.params[EYE_LEFT_X] + m_emotionCurr.params[EYE_LEFT_W]/2 ,
//                                    m_emotionCurr.params[EYE_LEFT_Y] - m_emotionCurr.params[EYE_LEFT_H]/2 +
//                                    m_emotionCurr.params[EYE_LEFT_LID_Y] - distanceLidToBrowCutBottom,   // top-righti
//                                m_emotionCurr.params[EYE_LEFT_X] - m_emotionCurr.params[EYE_LEFT_W]/2 +
//                                    (m_emotionCurr.params[EYE_LEFT_LID_ANGLE] > 0 ? m_emotionCurr.params[EYE_LEFT_W]:0),
//                                    m_emotionCurr.params[EYE_LEFT_Y] - m_emotionCurr.params[EYE_LEFT_H]/2 +
//                                    m_emotionCurr.params[EYE_LEFT_LID_Y] + distanceLidToBrowCutBottom);   // inner-bottom
//        }
//        // right eye
//        {
//            m_lcd->setDrawColor(1);
//            m_lcd->drawFilledEllipse(m_emotionCurr.params[EYE_RIGHT_X],
//                                     m_emotionCurr.params[EYE_RIGHT_Y],
//                                     m_emotionCurr.params[EYE_RIGHT_W] / 2, m_emotionCurr.params[EYE_RIGHT_H] / 2);
//            m_lcd->setDrawColor(0);

//            // Left eye brow cut at top (rectangle from top triangle vertices)
//            int absLidAngle = abs(m_emotionCurr.params[EYE_RIGHT_LID_ANGLE]);
//            int distanceLidToBrowCutBottom = (int)((double)(m_emotionCurr.params[EYE_RIGHT_W] / 2) *
//                                                   tan(M_PI / 180.0f * absLidAngle));
//            m_lcd->drawBox(m_emotionCurr.params[EYE_RIGHT_X] - m_emotionCurr.params[EYE_RIGHT_W]/2,
//                           m_emotionCurr.params[EYE_RIGHT_Y] - m_emotionCurr.params[EYE_RIGHT_H]/2,
//                           m_emotionCurr.params[EYE_RIGHT_W],
//                           m_emotionCurr.params[EYE_RIGHT_LID_Y]-
//                                distanceLidToBrowCutBottom);
//            // Left eye brow cut (slants down toward the nose)
//            m_lcd->drawTriangle(m_emotionCurr.params[EYE_RIGHT_X] - m_emotionCurr.params[EYE_RIGHT_W]/2,
//                                    m_emotionCurr.params[EYE_RIGHT_Y] - m_emotionCurr.params[EYE_RIGHT_H]/2 +
//                                    m_emotionCurr.params[EYE_RIGHT_LID_Y] - distanceLidToBrowCutBottom,   // top-left
//                                m_emotionCurr.params[EYE_RIGHT_X] + m_emotionCurr.params[EYE_RIGHT_W]/2 ,
//                                    m_emotionCurr.params[EYE_RIGHT_Y] - m_emotionCurr.params[EYE_RIGHT_H]/2 +
//                                    m_emotionCurr.params[EYE_RIGHT_LID_Y] - distanceLidToBrowCutBottom,   // top-righti
//                                m_emotionCurr.params[EYE_RIGHT_X] - m_emotionCurr.params[EYE_RIGHT_W]/2 +
//                                    (m_emotionCurr.params[EYE_RIGHT_LID_ANGLE] > 0 ? m_emotionCurr.params[EYE_RIGHT_W]:0),
//                                    m_emotionCurr.params[EYE_RIGHT_Y] - m_emotionCurr.params[EYE_RIGHT_H]/2 +
//                                    m_emotionCurr.params[EYE_RIGHT_LID_Y] + distanceLidToBrowCutBottom);   // inner-bottom
//        }
//    }
//        break;
//    case EMOTION_TICKLED: {
//        // left eye
//        {
//            m_lcd->setDrawColor(1);
//            m_lcd->drawArc(10,DISPLAY_HEIGHT,DISPLAY_WIDTH/2,90,45);
//        }
//        // right eye
//        {
//            m_lcd->setDrawColor(1);
//            m_lcd->drawArc(DISPLAY_WIDTH - 10,DISPLAY_HEIGHT,
//                                     DISPLAY_WIDTH / 2,135,90);
//        }
//    }
//        break;
//    }
//}

//void EmotionDisplay::drawRightEye()
//{
//    m_lcd->setDrawColor(1);
//    m_lcd->drawFilledEllipse(m_emotionCurr.params[EYE_RIGHT_X],
//                             m_emotionCurr.params[EYE_RIGHT_Y],
//                             m_emotionCurr.params[EYE_RIGHT_W] / 2, m_emotionCurr.params[EYE_RIGHT_H] / 2);

//    // 2. Carve out the angry eyebrows using Color 0 (Erase)
//    // This requires the drawTriangle() method added earlier
//    m_lcd->setDrawColor(0);

//    // Left eye brow cut at top (rectangle from top triangle vertices)
//    int absLidAngle = abs(m_emotionCurr.params[EYE_RIGHT_LID_ANGLE]);
//    int distanceLidToBrowCutBottom = (int)((double)(m_emotionCurr.params[EYE_RIGHT_W] / 2) *
//                                           tan(M_PI / 180.0f * absLidAngle));
//    m_lcd->drawBox(m_emotionCurr.params[EYE_RIGHT_X] - m_emotionCurr.params[EYE_RIGHT_W]/2,
//                   m_emotionCurr.params[EYE_RIGHT_Y] - m_emotionCurr.params[EYE_RIGHT_H]/2,
//                   m_emotionCurr.params[EYE_RIGHT_W],
//                   m_emotionCurr.params[EYE_RIGHT_LID_Y]-
//                        distanceLidToBrowCutBottom);
//    // Left eye brow cut (slants down toward the nose)
//    m_lcd->drawTriangle(m_emotionCurr.params[EYE_RIGHT_X] - m_emotionCurr.params[EYE_RIGHT_W]/2,
//                            m_emotionCurr.params[EYE_RIGHT_Y] - m_emotionCurr.params[EYE_RIGHT_H]/2 +
//                            m_emotionCurr.params[EYE_RIGHT_LID_Y] - distanceLidToBrowCutBottom,   // top-left
//                        m_emotionCurr.params[EYE_RIGHT_X] + m_emotionCurr.params[EYE_RIGHT_W]/2 ,
//                            m_emotionCurr.params[EYE_RIGHT_Y] - m_emotionCurr.params[EYE_RIGHT_H]/2 +
//                            m_emotionCurr.params[EYE_RIGHT_LID_Y] - distanceLidToBrowCutBottom,   // top-righti
//                        m_emotionCurr.params[EYE_RIGHT_X] - m_emotionCurr.params[EYE_RIGHT_W]/2 +
//                            (m_emotionCurr.params[EYE_RIGHT_LID_ANGLE] > 0 ? m_emotionCurr.params[EYE_RIGHT_W]:0),
//                            m_emotionCurr.params[EYE_RIGHT_Y] - m_emotionCurr.params[EYE_RIGHT_H]/2 +
//                            m_emotionCurr.params[EYE_RIGHT_LID_Y] + distanceLidToBrowCutBottom);   // inner-bottom
//}

//void EmotionDisplay::drawMouth()
//{
//    m_lcd->setDrawColor(1);
//    m_lcd->drawFilledEllipse(m_emotionCurr.params[MOUTH_X],
//                             m_emotionCurr.params[MOUTH_Y],
//                             m_emotionCurr.params[MOUTH_W]/2,
//                             m_emotionCurr.params[MOUTH_H]/2);

//    m_lcd->setDrawColor(0);
//    m_lcd->drawFilledEllipse(m_emotionCurr.params[MOUTH_X],
//                             m_emotionCurr.params[MOUTH_Y]
//                                - m_emotionCurr.params[MOUTH_H]/2
//                                - m_emotionCurr.params[MOUTH_H]/10,
//                             m_emotionCurr.params[MOUTH_W]/2,
//                             m_emotionCurr.params[MOUTH_H]/2);
//    m_lcd->setDrawColor(1);
//    m_lcd->drawArc(m_emotionCurr.params[MOUTH_X]+15,
//                   m_emotionCurr.params[MOUTH_Y]+m_emotionCurr.params[MOUTH_H]/2,10,180,0,true);
//    m_lcd->drawArc(m_emotionCurr.params[MOUTH_X]+m_emotionCurr.params[MOUTH_W]-15,
//                   m_emotionCurr.params[MOUTH_Y]+m_emotionCurr.params[MOUTH_H]/2,10,180,0,true);
//}

