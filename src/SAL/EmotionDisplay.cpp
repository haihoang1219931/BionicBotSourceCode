#include "ApplicationController.h"
#include "EmotionDisplay.h"
#include "LCDLibrary.h"

#define DISPLAY_WIDTH 128
#define DISPLAY_HEIGHT 64
#define EYE_WITH 40
#define EYE_HEIGHT 40
#define EYE_RADIUS 6
#define MOUTH_RADIUS 10
#define EYE_LEFT_CENTER_X 34
#define EYE_LEFT_CENTER_Y 32
#define EYE_RIGHT_CENTER_X 94
#define EYE_RIGHT_CENTER_Y 32
#define EYE_SPACE_X 60
#define EYE_OPEN_TIME 40
#define EYE_BLINK_TIME 5
#define MOUTH_HEIGHT 30
#define MOUTH_WIDTH 60
#define MOUTH_CENTER_X DISPLAY_WIDTH/2
#define MOUTH_CENTER_Y DISPLAY_HEIGHT*5/8
#ifndef max
#define max(a,b) a>b?a:b
#endif
#ifdef ESP32
    #include "esp_random.h"
    #ifndef rand
        #define rand esp_random
    #endif
#endif
EmotionDisplay::EmotionDisplay(ApplicationController* app, int width, int height):
    m_width(width),
    m_height(height),
    m_app(app)
{
    m_lcd = new LCDLibrary(m_frameData, 128, 64);
    m_emotion = EMOTION_STARTUP_1_LOGO;
    m_animTime = 30;
    m_emotionParam.curr[EYE_LEFT_X] = EYE_LEFT_CENTER_X;
    m_emotionParam.curr[EYE_LEFT_Y] = EYE_LEFT_CENTER_Y;
    m_emotionParam.curr[EYE_LEFT_W] = EYE_WITH;
    m_emotionParam.curr[EYE_LEFT_H] = EYE_HEIGHT;
    m_emotionParam.curr[EYE_LEFT_LID_Y] = EYE_HEIGHT/2;
    m_emotionParam.curr[EYE_LEFT_LID_ANGLE] = 45;
    m_emotionParam.curr[EYE_RIGHT_X] = EYE_RIGHT_CENTER_X;
    m_emotionParam.curr[EYE_RIGHT_Y] = EYE_RIGHT_CENTER_Y;
    m_emotionParam.curr[EYE_RIGHT_W] = EYE_WITH;
    m_emotionParam.curr[EYE_RIGHT_H] = EYE_HEIGHT;
    m_emotionParam.curr[EYE_RIGHT_LID_Y] = 0;
    m_emotionParam.curr[EYE_RIGHT_LID_ANGLE] = 30;
    m_emotionParam.curr[MOUTH_X] = MOUTH_CENTER_X;
    m_emotionParam.curr[MOUTH_Y] = MOUTH_CENTER_Y;
    m_emotionParam.curr[MOUTH_W] = MOUTH_WIDTH;
    m_emotionParam.curr[MOUTH_H] = MOUTH_HEIGHT;
}

void EmotionDisplay::setEmotionTarget(EMOTION emotion)
{
    m_displayState = DISPLAY_INIT;
    m_emotion = emotion;
    switch (m_emotion) {
    case EMOTION_STARTUP_1_LOGO: {
        m_animState = INIT_STARTUP;
    }
        break;
    case EMOTION_NORMAL_1_THICK_EYES: {
        m_animState = INIT_NORMAL_EYE;
        m_animTime = 30;
    }
        break;
    case EMOTION_NORMAL_2_THIN_EYES: {
        m_animState = INIT_THIN_EYE;
        m_animTime = 15;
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
        m_animState = INIT_ANGRY_LOADGUN;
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
    case MAX_EMOTION:
    default: {
        
    }
    }
}

void EmotionDisplay::setState(DISPLAY_STATE state)
{
    m_displayState = state;
}

void EmotionDisplay::setFaceParam(FACE_PARAM param, int value)
{
    m_emotionParam.curr[param] = value;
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

float EmotionDisplay::easeInQuad(float t) {
  return t * t;
}

float EmotionDisplay::easeInCubic(float t) {
  return t * t * t;
}

void EmotionDisplay::initEmotionTarget(FACE_PARAM param)
{   
    m_animFrameIndex = 0;
    int startParam = param == MAX_FACE_PARAM ? 0:param;
    int stopParam = param == MAX_FACE_PARAM ? MAX_FACE_PARAM - 1:param;
    for(int i=startParam; i<=stopParam; i++)
    {
        m_emotionParam.frameIndexCurr[i] = 0;
        m_emotionParam.frameCount[i] = m_animTime;
        m_emotionParam.dParam[i] = m_emotionParam.target[i] > m_emotionParam.curr[i] ? 1:
                                    (m_emotionParam.target[i] == m_emotionParam.curr[i]?0:-1);
        m_emotionParam.start[i] = m_emotionParam.curr[i];
#ifdef DEBUG_EMOTION
        m_app->printf("Init[%d] x[%d]/[%d] d[%d] ai[%d]\r\n",i,
                      m_emotionParam.curr[i],
                      m_emotionParam.target[i],
                      m_emotionCurr.dParam[i],
                      m_animFrameIndex);
#endif
    }
}

void EmotionDisplay::updateEmotionPos(FACE_PARAM param)
{
    m_animFrameIndex++;
    int startParam = param == MAX_FACE_PARAM ? 0:param;
    int stopParam = param == MAX_FACE_PARAM ? MAX_FACE_PARAM - 1:param;
    for(int i=startParam; i<=stopParam; i++)
    {
        int elapsed = m_emotionParam.frameIndexCurr[i]+1;
        int animDuration = m_emotionParam.frameCount[i];
        float easedT = easeInCubic((float)elapsed / (float)animDuration);
        m_emotionParam.curr[i] = m_emotionParam.start[i] +
                (int)((float)(m_emotionParam.target[i]-m_emotionParam.start[i])*easedT);
        m_emotionParam.frameIndexCurr[i]++;
#ifdef DEBUG_EMOTION
        m_app->printf("Update all[%d] x[%d]/[%d] d[%d] ai[%d]\r\n",i,
                      m_emotionParam.curr[i],
                      m_emotionParam.target[i],
                      m_emotionCurr.dParam[i],
                      m_animFrameIndex);
#endif
    }
}

bool EmotionDisplay::isEmotionReachTarget(FACE_PARAM param)
{
    bool isAllMotionDone = true;
    int startParam = param == MAX_FACE_PARAM ? 0:param;
    int stopParam = param == MAX_FACE_PARAM ? MAX_FACE_PARAM - 1:param;
    for(int i=startParam; i<=stopParam; i++) {
        if(m_emotionParam.curr[i] * m_emotionParam.dParam[i] <
                m_emotionParam.target[i] * m_emotionParam.dParam[i]) {
            isAllMotionDone = false;
            break;
        }
    }
    return isAllMotionDone;
}

void EmotionDisplay::displayMainFuntion()
{
    switch (m_displayState) {
    case DISPLAY_IDLE: {
        // Do nothing
    }
        break;
    case DISPLAY_INIT: {
        m_displayState = DISPLAY_MOVE;
    }
        break;
    case DISPLAY_MOVE: {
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
        case MAX_EMOTION: {
            // Implement delay logic if needed
        }
            break;
        }
    }
        break;
    case DISPLAY_DONE: {
        // Implement delay logic if needed
    }
        break;
    case DISPLAY_DELAY: {
        // Implement delay logic if needed
    }
        break;
    }

}

void EmotionDisplay::emotionShowLogoLoop()
{
    switch(m_animState) {
    case INIT_STARTUP: {
        m_animFrameIndex = 0;
        m_animState = SHOW_STARTUP;
    }
        break;
    case SHOW_STARTUP: {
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
        break;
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
        m_emotionParam.curr[EYE_LEFT_X] = EYE_LEFT_CENTER_X;
        m_emotionParam.curr[EYE_LEFT_Y] = EYE_LEFT_CENTER_Y;
        m_emotionParam.curr[EYE_LEFT_W] = EYE_WITH;
        m_emotionParam.curr[EYE_LEFT_H] = EYE_HEIGHT;
        m_emotionParam.curr[EYE_RIGHT_X] = EYE_RIGHT_CENTER_X;
        m_emotionParam.curr[EYE_RIGHT_Y] = EYE_RIGHT_CENTER_Y;
        m_emotionParam.curr[EYE_RIGHT_W] = EYE_WITH;
        m_emotionParam.curr[EYE_RIGHT_H] = EYE_HEIGHT;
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
        m_emotionParam.target[EYE_LEFT_X] = EYE_LEFT_CENTER_X + 10;
        m_emotionParam.target[EYE_RIGHT_X] = EYE_RIGHT_CENTER_X + 10;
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
        m_emotionParam.target[EYE_LEFT_X] = EYE_LEFT_CENTER_X - 10;
        m_emotionParam.target[EYE_RIGHT_X] = EYE_RIGHT_CENTER_X - 10;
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
        m_emotionParam.target[EYE_LEFT_X] = EYE_LEFT_CENTER_X;
        m_emotionParam.target[EYE_RIGHT_X] = EYE_RIGHT_CENTER_X;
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
            m_displayState = DISPLAY_DONE;
        }
    }
        break;
    }
    m_lcd->clearBuffer();
    // left eye
    m_lcd->setDrawColor(1);
    m_lcd->drawFilledEllipse(m_emotionParam.curr[EYE_LEFT_X],
                             m_emotionParam.curr[EYE_LEFT_Y],
                             m_emotionParam.curr[EYE_LEFT_W] / 2, m_emotionParam.curr[EYE_LEFT_H] / 2);
    // right eye
    m_lcd->setDrawColor(1);
    m_lcd->drawFilledEllipse(m_emotionParam.curr[EYE_RIGHT_X],
                             m_emotionParam.curr[EYE_RIGHT_Y],
                             m_emotionParam.curr[EYE_RIGHT_W] / 2, m_emotionParam.curr[EYE_RIGHT_H] / 2);
    m_animFrameIndex++;
}

void EmotionDisplay::emotionNormalThinEyes()
{
    switch(m_animState) {
    case INIT_THIN_EYE: {
        m_emotionParam.curr[EYE_LEFT_X] = EYE_LEFT_CENTER_X;
        m_emotionParam.curr[EYE_LEFT_Y] = EYE_LEFT_CENTER_Y;
        m_emotionParam.curr[EYE_LEFT_W] = EYE_WITH/2;
        m_emotionParam.curr[EYE_LEFT_H] = EYE_HEIGHT;
        m_emotionParam.curr[EYE_RIGHT_X] = EYE_RIGHT_CENTER_X;
        m_emotionParam.curr[EYE_RIGHT_Y] = EYE_RIGHT_CENTER_Y;
        m_emotionParam.curr[EYE_RIGHT_W] = EYE_WITH/2;
        m_emotionParam.curr[EYE_RIGHT_H] = EYE_HEIGHT;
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
        m_emotionParam.target[EYE_LEFT_H] = 10;
        m_emotionParam.target[EYE_RIGHT_H] = 10;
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
        m_emotionParam.target[EYE_LEFT_H] = EYE_HEIGHT;
        m_emotionParam.target[EYE_RIGHT_H] = EYE_HEIGHT;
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
            m_displayState = DISPLAY_DONE;
        }
    }
        break;
    }
    m_lcd->clearBuffer();
    // left eye
    m_lcd->setDrawColor(1);
    m_lcd->drawFilledEllipse(m_emotionParam.curr[EYE_LEFT_X],
                             m_emotionParam.curr[EYE_LEFT_Y],
                             m_emotionParam.curr[EYE_LEFT_W] / 2, m_emotionParam.curr[EYE_LEFT_H] / 2);
    // right eye
    m_lcd->setDrawColor(1);
    m_lcd->drawFilledEllipse(m_emotionParam.curr[EYE_RIGHT_X],
                             m_emotionParam.curr[EYE_RIGHT_Y],
                             m_emotionParam.curr[EYE_RIGHT_W] / 2, m_emotionParam.curr[EYE_RIGHT_H] / 2);
    m_animFrameIndex++;
}

void EmotionDisplay::emotionHappySmile()
{
    switch(m_animState) {
    case INIT_HAPPY_SMILE: {
        m_emotionParam.curr[EYE_LEFT_X] = EYE_LEFT_CENTER_X;
        m_emotionParam.curr[EYE_LEFT_Y] = EYE_LEFT_CENTER_Y;
        m_emotionParam.curr[EYE_LEFT_W] = EYE_WITH;
        m_emotionParam.curr[EYE_LEFT_H] = EYE_HEIGHT;
        m_emotionParam.curr[EYE_RIGHT_X] = EYE_RIGHT_CENTER_X;
        m_emotionParam.curr[EYE_RIGHT_Y] = EYE_RIGHT_CENTER_Y;
        m_emotionParam.curr[EYE_RIGHT_W] = EYE_WITH;
        m_emotionParam.curr[EYE_RIGHT_H] = EYE_HEIGHT;
        m_animState = SHOW_THIN_EYE;
        m_animFrameIndex = 0;
    }
        break;
    case SHOW_HAPPY_SMILE: {
        if(m_animFrameIndex == 60) {
            m_displayState = DISPLAY_DONE;
        }
    }
        break;
    }
    m_lcd->clearBuffer();
    // left eye
    m_lcd->setDrawColor(1);
    m_lcd->drawFilledEllipse(m_emotionParam.curr[EYE_LEFT_X],
                             m_emotionParam.curr[EYE_LEFT_Y],
                             m_emotionParam.curr[EYE_LEFT_W]/2, m_emotionParam.curr[EYE_LEFT_H]/2);
    m_lcd->setDrawColor(0);
    m_lcd->drawFilledEllipse(m_emotionParam.curr[EYE_LEFT_X],
                             m_emotionParam.curr[EYE_LEFT_Y]+10,
                             m_emotionParam.curr[EYE_LEFT_W]/2, m_emotionParam.curr[EYE_LEFT_H]/2);
    // right eye
    m_lcd->setDrawColor(1);
    m_lcd->drawFilledEllipse(m_emotionParam.curr[EYE_RIGHT_X],
                             m_emotionParam.curr[EYE_RIGHT_Y],
                             m_emotionParam.curr[EYE_RIGHT_W]/2, m_emotionParam.curr[EYE_RIGHT_H]/2);
    m_lcd->setDrawColor(0);
    m_lcd->drawFilledEllipse(m_emotionParam.curr[EYE_RIGHT_X],
                             m_emotionParam.curr[EYE_RIGHT_Y]+10,
                             m_emotionParam.curr[EYE_RIGHT_W]/2, m_emotionParam.curr[EYE_RIGHT_H]/2);
    m_animFrameIndex++;
}

void EmotionDisplay::emotionHappyNormalLaugh()
{
    switch(m_animState) {
    case INIT_HAPPY_LAUGH: {
        m_emotionParam.curr[EYE_LEFT_X] = EYE_LEFT_CENTER_X;
        m_emotionParam.curr[EYE_LEFT_Y] = EYE_LEFT_CENTER_Y/2;
        m_emotionParam.curr[EYE_LEFT_W] = EYE_WITH/2;
        m_emotionParam.curr[EYE_LEFT_H] = EYE_HEIGHT/2;
        m_emotionParam.curr[EYE_RIGHT_X] = EYE_RIGHT_CENTER_X;
        m_emotionParam.curr[EYE_RIGHT_Y] = EYE_RIGHT_CENTER_Y/2;
        m_emotionParam.curr[EYE_RIGHT_W] = EYE_WITH/2;
        m_emotionParam.curr[EYE_RIGHT_H] = EYE_HEIGHT/2;
        m_animState = SHOW_HAPPY_LAUGH;
        m_animFrameIndex = 0;
    }
        break;
    case SHOW_HAPPY_LAUGH: {
        m_emotionParam.curr[EYE_LEFT_H] = EYE_HEIGHT*3/8 +
                sin((float)m_animFrameIndex/10.0f*M_PI)*EYE_HEIGHT/8;
        m_emotionParam.curr[EYE_RIGHT_H] = EYE_HEIGHT*3/8 +
                sin((float)m_animFrameIndex/10.0f*M_PI)*EYE_HEIGHT/8;
        m_emotionParam.curr[MOUTH_H] = MOUTH_HEIGHT*3/4 +
                sin((float)m_animFrameIndex/10.0f*M_PI)*MOUTH_HEIGHT/4;
        m_emotionParam.curr[MOUTH_Y] = MOUTH_CENTER_Y +
                sin((float)m_animFrameIndex/30.0f*M_PI)*1;
        if(m_animFrameIndex == 60) {
            m_displayState = DISPLAY_DONE;
        }
    }
        break;
    }
    m_lcd->clearBuffer();
    // mouth
    m_lcd->setDrawColor(1);
    m_lcd->drawFilledEllipse(m_emotionParam.curr[MOUTH_X],
                             m_emotionParam.curr[MOUTH_Y],
                             m_emotionParam.curr[MOUTH_W]/2, m_emotionParam.curr[MOUTH_H]/2);
    m_lcd->setDrawColor(0);
    m_lcd->drawFilledEllipse(m_emotionParam.curr[MOUTH_X],
                             m_emotionParam.curr[MOUTH_Y]-m_emotionParam.curr[MOUTH_H]/2-5,
                             m_emotionParam.curr[MOUTH_W]/2, m_emotionParam.curr[MOUTH_H]/2);

    // left eye
    m_lcd->setDrawColor(1);
    m_lcd->drawLine(m_emotionParam.curr[EYE_LEFT_X],
                             m_emotionParam.curr[EYE_LEFT_Y]-m_emotionParam.curr[EYE_LEFT_H]/2,
                    m_emotionParam.curr[EYE_LEFT_X]+m_emotionParam.curr[EYE_LEFT_W]/2,
                                                 m_emotionParam.curr[EYE_LEFT_Y]);
    m_lcd->drawLine(m_emotionParam.curr[EYE_LEFT_X]-m_emotionParam.curr[EYE_LEFT_W]/3,
                             m_emotionParam.curr[EYE_LEFT_Y]+m_emotionParam.curr[EYE_LEFT_H]/2,
                    m_emotionParam.curr[EYE_LEFT_X]+m_emotionParam.curr[EYE_LEFT_W]/2,
                                                 m_emotionParam.curr[EYE_LEFT_Y]);
    // right eye
    m_lcd->setDrawColor(1);
    m_lcd->drawLine(m_emotionParam.curr[EYE_RIGHT_X],
                             m_emotionParam.curr[EYE_RIGHT_Y]-m_emotionParam.curr[EYE_RIGHT_H]/2,
                    m_emotionParam.curr[EYE_RIGHT_X]-m_emotionParam.curr[EYE_RIGHT_W]/2,
                                                 m_emotionParam.curr[EYE_RIGHT_Y]);
    m_lcd->drawLine(m_emotionParam.curr[EYE_RIGHT_X]+m_emotionParam.curr[EYE_RIGHT_W]/3,
                             m_emotionParam.curr[EYE_RIGHT_Y]+m_emotionParam.curr[EYE_RIGHT_H]/2,
                    m_emotionParam.curr[EYE_RIGHT_X]-m_emotionParam.curr[EYE_RIGHT_W]/2,
                                                 m_emotionParam.curr[EYE_RIGHT_Y]);
    m_animFrameIndex++;
}

void EmotionDisplay::emotionHappyExtremeLaugh()
{
    switch(m_animState) {
    case INIT_HAPPY_EX_LAUGH: {
        m_emotionParam.curr[EYE_LEFT_X] = DISPLAY_WIDTH/2;
        m_emotionParam.curr[EYE_LEFT_Y] = EYE_LEFT_CENTER_Y/2;
        m_emotionParam.curr[EYE_LEFT_W] = EYE_WITH*2+EYE_SPACE_X;
        m_emotionParam.curr[EYE_LEFT_H] = EYE_HEIGHT/2;
        m_emotionParam.curr[EYE_RIGHT_X] = DISPLAY_WIDTH/2;
        m_emotionParam.curr[EYE_RIGHT_Y] = EYE_RIGHT_CENTER_Y/2;
        m_emotionParam.curr[EYE_RIGHT_W] = EYE_WITH*2+EYE_SPACE_X;
        m_emotionParam.curr[EYE_RIGHT_H] = EYE_HEIGHT/2;
        m_animState = SHOW_HAPPY_EX_LAUGH;
        m_animFrameIndex = 0;
    }
        break;
    case SHOW_HAPPY_EX_LAUGH: {
        m_emotionParam.curr[EYE_LEFT_H] = EYE_HEIGHT*3/8 +
                sin((float)m_animFrameIndex/10.0f*M_PI)*EYE_HEIGHT/8;
        m_emotionParam.curr[EYE_RIGHT_H] = EYE_HEIGHT*3/8 +
                sin((float)m_animFrameIndex/10.0f*M_PI)*EYE_HEIGHT/8;
        m_emotionParam.curr[MOUTH_H] = MOUTH_HEIGHT*3/4 +
                sin((float)m_animFrameIndex/10.0f*M_PI)*MOUTH_HEIGHT/4;
        m_emotionParam.curr[MOUTH_Y] = MOUTH_CENTER_Y +
                sin((float)m_animFrameIndex/30.0f*M_PI)*1;
        if(m_animFrameIndex == 60) {
            m_displayState = DISPLAY_DONE;
        }
    }
        break;
    }
    m_lcd->clearBuffer();
    // mouth
    m_lcd->setDrawColor(1);
    m_lcd->drawFilledEllipse(m_emotionParam.curr[MOUTH_X],
                             m_emotionParam.curr[MOUTH_Y],
                             m_emotionParam.curr[MOUTH_W]/2, m_emotionParam.curr[MOUTH_H]/2);
    m_lcd->setDrawColor(0);
    m_lcd->drawFilledEllipse(m_emotionParam.curr[MOUTH_X],
                             m_emotionParam.curr[MOUTH_Y]-m_emotionParam.curr[MOUTH_H]/2-5,
                             m_emotionParam.curr[MOUTH_W]/2, m_emotionParam.curr[MOUTH_H]/2);

    // left eye
    m_lcd->setDrawColor(1);
    m_lcd->drawLine(m_emotionParam.curr[EYE_LEFT_X]-m_emotionParam.curr[EYE_LEFT_W]/5,
                            m_emotionParam.curr[EYE_LEFT_Y]-m_emotionParam.curr[EYE_LEFT_H]/2,
                    m_emotionParam.curr[EYE_LEFT_X]+m_emotionParam.curr[EYE_LEFT_W]/4,
                            m_emotionParam.curr[EYE_LEFT_Y]+m_emotionParam.curr[EYE_LEFT_H]/2);
    // right eye
//    m_lcd->setDrawColor(1);
    m_lcd->drawLine(m_emotionParam.curr[EYE_RIGHT_X]+m_emotionParam.curr[EYE_RIGHT_W]/5,
                            m_emotionParam.curr[EYE_RIGHT_Y]-m_emotionParam.curr[EYE_LEFT_H]/2,
                    m_emotionParam.curr[EYE_RIGHT_X]-m_emotionParam.curr[EYE_RIGHT_W]/4,
                            m_emotionParam.curr[EYE_RIGHT_Y]+m_emotionParam.curr[EYE_RIGHT_H]/2);
    m_animFrameIndex++;
}

void EmotionDisplay::emotionAngryShowEyes()
{
    switch(m_animState) {
    case INIT_ANGRY_EYES: {
        m_emotionParam.curr[EYE_LEFT_X] = EYE_LEFT_CENTER_X;
        m_emotionParam.curr[EYE_LEFT_Y] = EYE_LEFT_CENTER_Y*4/5;
        m_emotionParam.curr[EYE_LEFT_W] = EYE_WITH;
        m_emotionParam.curr[EYE_LEFT_H] = EYE_HEIGHT*2/3;
        m_emotionParam.curr[EYE_RIGHT_X] = EYE_RIGHT_CENTER_X;
        m_emotionParam.curr[EYE_RIGHT_Y] = EYE_RIGHT_CENTER_Y*4/5;
        m_emotionParam.curr[EYE_RIGHT_W] = EYE_WITH;
        m_emotionParam.curr[EYE_RIGHT_H] = EYE_HEIGHT*2/3;
        m_animState = SHOW_ANGRY_EYES;
        m_animFrameIndex = 0;
    }
        break;
    case SHOW_ANGRY_EYES: {
        if(m_animFrameIndex == 30) {
            m_displayState = DISPLAY_DONE;
        }
    }
        break;
    }
    m_lcd->clearBuffer();
    // left eye
    m_lcd->setDrawColor(1);
    m_lcd->drawRBox(m_emotionParam.curr[EYE_LEFT_X]- m_emotionParam.curr[EYE_LEFT_W]/2,
                             m_emotionParam.curr[EYE_LEFT_Y] - m_emotionParam.curr[EYE_LEFT_H]/2,
                             m_emotionParam.curr[EYE_LEFT_W], m_emotionParam.curr[EYE_LEFT_H],EYE_RADIUS);
    m_lcd->setDrawColor(0);
    m_lcd->drawTriangle(m_emotionParam.curr[EYE_LEFT_X] - m_emotionParam.curr[EYE_LEFT_W]/2 + 2,
                        m_emotionParam.curr[EYE_LEFT_Y] - m_emotionParam.curr[EYE_LEFT_H]/2,
                        m_emotionParam.curr[EYE_LEFT_X] + m_emotionParam.curr[EYE_LEFT_W]/2,
                        m_emotionParam.curr[EYE_LEFT_Y] - m_emotionParam.curr[EYE_LEFT_H]/2,
                        m_emotionParam.curr[EYE_LEFT_X] + m_emotionParam.curr[EYE_LEFT_W]/2,
                        m_emotionParam.curr[EYE_LEFT_Y] + m_emotionParam.curr[EYE_LEFT_H]/2-5);
    // right eye
    m_lcd->setDrawColor(1);
    m_lcd->drawRBox(m_emotionParam.curr[EYE_RIGHT_X] - m_emotionParam.curr[EYE_RIGHT_W]/2,
                             m_emotionParam.curr[EYE_RIGHT_Y] - m_emotionParam.curr[EYE_RIGHT_H]/2,
                             m_emotionParam.curr[EYE_RIGHT_W], m_emotionParam.curr[EYE_RIGHT_H],EYE_RADIUS);
    m_lcd->setDrawColor(0);
    m_lcd->drawTriangle(m_emotionParam.curr[EYE_RIGHT_X] + m_emotionParam.curr[EYE_RIGHT_W]/2 - 2,
                        m_emotionParam.curr[EYE_RIGHT_Y] - m_emotionParam.curr[EYE_RIGHT_H]/2,
                        m_emotionParam.curr[EYE_RIGHT_X] - m_emotionParam.curr[EYE_RIGHT_W]/2,
                        m_emotionParam.curr[EYE_RIGHT_Y] - m_emotionParam.curr[EYE_RIGHT_H]/2,
                        m_emotionParam.curr[EYE_RIGHT_X] - m_emotionParam.curr[EYE_RIGHT_W]/2,
                        m_emotionParam.curr[EYE_RIGHT_Y] + m_emotionParam.curr[EYE_RIGHT_H]/2-5);
    m_animFrameIndex++;
}

void EmotionDisplay::emotionAngryShowTeeth()
{
    switch(m_animState) {
    case INIT_ANGRY_EYES: {
        m_emotionParam.curr[EYE_LEFT_X] = EYE_LEFT_CENTER_X;
        m_emotionParam.curr[EYE_LEFT_Y] = EYE_LEFT_CENTER_Y*3/5;
        m_emotionParam.curr[EYE_LEFT_W] = EYE_WITH;
        m_emotionParam.curr[EYE_LEFT_H] = EYE_HEIGHT*2/3;
        m_emotionParam.curr[EYE_RIGHT_X] = EYE_RIGHT_CENTER_X;
        m_emotionParam.curr[EYE_RIGHT_Y] = EYE_RIGHT_CENTER_Y*3/5;
        m_emotionParam.curr[EYE_RIGHT_W] = EYE_WITH;
        m_emotionParam.curr[EYE_RIGHT_H] = EYE_HEIGHT*2/3;
        m_emotionParam.curr[MOUTH_X] = MOUTH_CENTER_X;
        m_emotionParam.curr[MOUTH_Y] = MOUTH_CENTER_Y+5;
        m_emotionParam.curr[MOUTH_W] = MOUTH_WIDTH;
        m_emotionParam.curr[MOUTH_H] = MOUTH_HEIGHT/2;
        m_animState = SHOW_ANGRY_EYES;
        m_animFrameIndex = 0;
    }
        break;
    case SHOW_ANGRY_EYES: {
        m_emotionParam.curr[MOUTH_X] = MOUTH_CENTER_X - 5 + (rand()%3);
        m_emotionParam.curr[MOUTH_Y] = MOUTH_CENTER_Y - 5 + 5 + (rand()%3);
        if(m_animFrameIndex == 45) {
            m_displayState = DISPLAY_DONE;
        }
    }
        break;
    }
    m_lcd->clearBuffer();
    // left eye
    m_lcd->setDrawColor(1);
    m_lcd->drawRBox(m_emotionParam.curr[EYE_LEFT_X]- m_emotionParam.curr[EYE_LEFT_W]/2,
                             m_emotionParam.curr[EYE_LEFT_Y] - m_emotionParam.curr[EYE_LEFT_H]/2,
                             m_emotionParam.curr[EYE_LEFT_W], m_emotionParam.curr[EYE_LEFT_H],EYE_RADIUS);
    m_lcd->setDrawColor(0);
    m_lcd->drawTriangle(m_emotionParam.curr[EYE_LEFT_X] - m_emotionParam.curr[EYE_LEFT_W]/2 + 2,
                        m_emotionParam.curr[EYE_LEFT_Y] - m_emotionParam.curr[EYE_LEFT_H]/2,
                        m_emotionParam.curr[EYE_LEFT_X] + m_emotionParam.curr[EYE_LEFT_W]/2,
                        m_emotionParam.curr[EYE_LEFT_Y] - m_emotionParam.curr[EYE_LEFT_H]/2,
                        m_emotionParam.curr[EYE_LEFT_X] + m_emotionParam.curr[EYE_LEFT_W]/2,
                        m_emotionParam.curr[EYE_LEFT_Y] + m_emotionParam.curr[EYE_LEFT_H]/2-5);
    // right eye
    m_lcd->setDrawColor(1);
    m_lcd->drawRBox(m_emotionParam.curr[EYE_RIGHT_X] - m_emotionParam.curr[EYE_RIGHT_W]/2,
                             m_emotionParam.curr[EYE_RIGHT_Y] - m_emotionParam.curr[EYE_RIGHT_H]/2,
                             m_emotionParam.curr[EYE_RIGHT_W], m_emotionParam.curr[EYE_RIGHT_H],EYE_RADIUS);
    m_lcd->setDrawColor(0);
    m_lcd->drawTriangle(m_emotionParam.curr[EYE_RIGHT_X] + m_emotionParam.curr[EYE_RIGHT_W]/2 - 2,
                        m_emotionParam.curr[EYE_RIGHT_Y] - m_emotionParam.curr[EYE_RIGHT_H]/2,
                        m_emotionParam.curr[EYE_RIGHT_X] - m_emotionParam.curr[EYE_RIGHT_W]/2,
                        m_emotionParam.curr[EYE_RIGHT_Y] - m_emotionParam.curr[EYE_RIGHT_H]/2,
                        m_emotionParam.curr[EYE_RIGHT_X] - m_emotionParam.curr[EYE_RIGHT_W]/2,
                        m_emotionParam.curr[EYE_RIGHT_Y] + m_emotionParam.curr[EYE_RIGHT_H]/2-5);

    // mouth
    m_lcd->setDrawColor(1);
    m_lcd->drawRBox(m_emotionParam.curr[MOUTH_X] - m_emotionParam.curr[MOUTH_W]/2,
                             m_emotionParam.curr[MOUTH_Y] - m_emotionParam.curr[MOUTH_H]/2,
                             m_emotionParam.curr[MOUTH_W], m_emotionParam.curr[MOUTH_H],MOUTH_RADIUS);
    m_lcd->setDrawColor(0);
    int numTeeth = 4;
    for(int i=1; i< numTeeth; i++) {
        m_lcd->drawLine(m_emotionParam.curr[MOUTH_X] - m_emotionParam.curr[MOUTH_W]/2 +
                            i*m_emotionParam.curr[MOUTH_W]/numTeeth,
                        m_emotionParam.curr[MOUTH_Y] - m_emotionParam.curr[MOUTH_H]/2,
                        m_emotionParam.curr[MOUTH_X] - m_emotionParam.curr[MOUTH_W]/2 +
                            i*m_emotionParam.curr[MOUTH_W]/numTeeth,
                        m_emotionParam.curr[MOUTH_Y] + m_emotionParam.curr[MOUTH_H]/2);
    }
    m_animFrameIndex++;
}

// Frame 0: Revolver hammer uncocked (resting forward), 110x50px
const uint8_t revolver_uncocked[] = {
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x7C, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x7C, 0x00, 0x00, 0x00, 0x00,
  0x00, 0xFC, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x7E, 0x00, 0x00, 0x00, 0x00,
  0x00, 0xFC, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x7E, 0x03, 0x00, 0x00, 0x00,
  0x01, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFC, 0x0D, 0x80, 0x00, 0x00,
  0x03, 0x00, 0x00, 0x00, 0x00, 0x00, 0x1F, 0xFF, 0xFF, 0xFD, 0xF7, 0x00, 0x00, 0x00,
  0x03, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xF3, 0xFF, 0xFF, 0xDF, 0xFE, 0x00, 0x00, 0x00,
  0x03, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xF7, 0xFF, 0xFF, 0xFF, 0xF8, 0x00, 0x00, 0x00,
  0x03, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xF7, 0x00, 0x01, 0xFF, 0xF8, 0x00, 0x00, 0x00,
  0x03, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xF7, 0x00, 0x01, 0xFF, 0xFC, 0x00, 0x00, 0x00,
  0x03, 0xFF, 0xFF, 0xFF, 0x80, 0x00, 0x17, 0x00, 0x01, 0xFC, 0x1E, 0x00, 0x00, 0x00,
  0x03, 0xFF, 0xFF, 0xFF, 0xBF, 0xFF, 0xF7, 0xFF, 0xFF, 0xFC, 0x1E, 0x00, 0x00, 0x00,
  0x01, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xF7, 0xFF, 0xFF, 0xFF, 0xFF, 0x00, 0x00, 0x00,
  0x01, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xF7, 0xFF, 0xFF, 0xFF, 0xFF, 0x80, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x07, 0x00, 0x01, 0xFF, 0xFF, 0x80, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x07, 0x00, 0x01, 0xFF, 0xFF, 0xC0, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x07, 0x00, 0x01, 0xFF, 0xFF, 0xE0, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x07, 0xFF, 0xFF, 0xFF, 0xFF, 0xF0, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x07, 0xFF, 0xFF, 0xFF, 0xFF, 0xF0, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0xFF, 0xFF, 0xDE, 0xDB, 0x78, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0F, 0xFF, 0xFF, 0xFF, 0xB6, 0xD8, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0F, 0xFF, 0xFF, 0xFF, 0x6D, 0xB8, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x30, 0x30, 0x7E, 0xDB, 0x78, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x30, 0x30, 0x7F, 0xB6, 0xDC, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x30, 0x30, 0x7F, 0x6D, 0xBC, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x30, 0x30, 0x7E, 0xDB, 0x6E, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x30, 0x60, 0x67, 0xB6, 0xDE, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x30, 0x60, 0x67, 0x6D, 0xB7, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x10, 0xC0, 0x43, 0xDB, 0x6F, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x08, 0x00, 0x87, 0xB6, 0xDB, 0x80, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x07, 0xFF, 0x03, 0x6D, 0xB7, 0x80, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0xFE, 0x01, 0xDB, 0x6D, 0x80, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xF6, 0xDB, 0xC0, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x6D, 0xB6, 0xC0, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xDB, 0x6D, 0xE0, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x76, 0xDB, 0x60, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x3D, 0xB6, 0xF0, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x1B, 0x6D, 0xB0, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x1E, 0xDB, 0x78, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0D, 0xB6, 0xD8, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0F, 0xFF, 0xFC, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x07, 0xFF, 0xFC, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0xFF, 0xFC, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};

// Frame 1: Revolver hammer cocked (pulled back), 110x50px
const uint8_t revolver_cocked[] = {
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x7C, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x7C, 0x00, 0x00, 0x00, 0x00,
  0x00, 0xFC, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x7E, 0x00, 0x00, 0x00, 0x00,
  0x00, 0xFC, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x7E, 0x00, 0x00, 0x00, 0x00,
  0x01, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFC, 0x00, 0x00, 0x00, 0x00,
  0x03, 0x00, 0x00, 0x00, 0x00, 0x00, 0x1F, 0xFF, 0xFF, 0xFC, 0x00, 0x00, 0x00, 0x00,
  0x03, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xF3, 0xFF, 0xFF, 0xDF, 0xFC, 0x10, 0x00, 0x00,
  0x03, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xF7, 0xFF, 0xFF, 0xFF, 0xFF, 0xF0, 0x00, 0x00,
  0x03, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xF7, 0x00, 0x01, 0xFF, 0xFF, 0xF8, 0x00, 0x00,
  0x03, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xF7, 0x00, 0x01, 0xFF, 0xFF, 0x80, 0x00, 0x00,
  0x03, 0xFF, 0xFF, 0xFF, 0x80, 0x00, 0x17, 0x00, 0x01, 0xFC, 0x1E, 0x70, 0x00, 0x00,
  0x03, 0xFF, 0xFF, 0xFF, 0xBF, 0xFF, 0xF7, 0xFF, 0xFF, 0xFC, 0x1E, 0x00, 0x00, 0x00,
  0x01, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xF7, 0xFF, 0xFF, 0xFF, 0xFF, 0x00, 0x00, 0x00,
  0x01, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xF7, 0xFF, 0xFF, 0xFF, 0xFF, 0x80, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x07, 0x00, 0x01, 0xFF, 0xFF, 0x80, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x07, 0x00, 0x01, 0xFF, 0xFF, 0xC0, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x07, 0x00, 0x01, 0xFF, 0xFF, 0xE0, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x07, 0xFF, 0xFF, 0xFF, 0xFF, 0xF0, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x07, 0xFF, 0xFF, 0xFF, 0xFF, 0xF0, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0xFF, 0xFF, 0xDE, 0xDB, 0x78, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0F, 0xFF, 0xFF, 0xFF, 0xB6, 0xD8, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0F, 0xFF, 0xFF, 0xFF, 0x6D, 0xB8, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x30, 0x30, 0x7E, 0xDB, 0x78, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x30, 0x30, 0x7F, 0xB6, 0xDC, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x30, 0x30, 0x7F, 0x6D, 0xBC, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x30, 0x30, 0x7E, 0xDB, 0x6E, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x30, 0x60, 0x67, 0xB6, 0xDE, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x30, 0x60, 0x67, 0x6D, 0xB7, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x10, 0xC0, 0x43, 0xDB, 0x6F, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x08, 0x00, 0x87, 0xB6, 0xDB, 0x80, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x07, 0xFF, 0x03, 0x6D, 0xB7, 0x80, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0xFE, 0x01, 0xDB, 0x6D, 0x80, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xF6, 0xDB, 0xC0, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x6D, 0xB6, 0xC0, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xDB, 0x6D, 0xE0, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x76, 0xDB, 0x60, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x3D, 0xB6, 0xF0, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x1B, 0x6D, 0xB0, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x1E, 0xDB, 0x78, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0D, 0xB6, 0xD8, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0F, 0xFF, 0xFC, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x07, 0xFF, 0xFC, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0xFF, 0xFC, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};
void EmotionDisplay::drawRevolverCylinder(int cx, int cy, int radius, float angleDeg, int numBullets) {
  const int TOTAL_CHAMBERS = 6;

  // Proportional dimensions scaled to the outer radius
  int holeOrbitR  = round(radius * 0.56f); // Distance from center to each chamber
  int chamberR    = max(2, (int)round(radius * 0.23f)); // Radius of each chamber
  int centerPinR  = max(1, (int)round(radius * 0.14f)); // Center extractor rod pin
  int fluteCutR   = max(1, (int)round(radius * 0.13f)); // Outer cylinder flutes

  float baseRad = angleDeg * M_PI / 180.0f;

  // 1. Draw solid white cylinder body
  m_lcd->setDrawColor(1);
  m_lcd->drawDisc(cx, cy, radius);

  // 2. Carve outer fluted scallops between chambers (offset by 30 deg / PI/6)
  m_lcd->setDrawColor(0);
  for (int i = 0; i < TOTAL_CHAMBERS; i++) {
    float fluteAngle = baseRad + (i * M_PI / 3.0f) + (M_PI / 6.0f);
    int fx = cx + round(cos(fluteAngle) * (radius + 1));
    int fy = cy + round(sin(fluteAngle) * (radius + 1));
    m_lcd->drawDisc(fx, fy, fluteCutR);
  }

  // Re-draw crisp outer rim outline
  m_lcd->setDrawColor(1);
  m_lcd->drawCircle(cx, cy, radius);

  // 3. Draw the 6 chambers (loaded bullets vs. empty holes)
  for (int i = 0; i < TOTAL_CHAMBERS; i++) {
    // Start at top (12 o'clock = -PI/2) and step clockwise by 60 deg (PI/3)
    float theta = baseRad - (M_PI / 2.0f) + (i * M_PI / 3.0f);
    int bx = cx + round(cos(theta) * holeOrbitR);
    int by = cy + round(sin(theta) * holeOrbitR);

    // Punch dark chamber recess out of the white cylinder face
    m_lcd->setDrawColor(0);
    m_lcd->drawDisc(bx, by, chamberR);

    if (i < numBullets) {
      // Loaded bullet bottom: white brass rim + dark primer dot in center
      m_lcd->setDrawColor(1);
      m_lcd->drawCircle(bx, by, chamberR - 1);
      if (chamberR >= 4) {
        m_lcd->drawPixel(bx, by); // Firing pin / primer detail
      }
    } else {
      // Empty chamber: thin inner wall ring
      m_lcd->setDrawColor(1);
      m_lcd->drawCircle(bx, by, chamberR);
    }
  }

  // 4. Draw center extractor pin
  m_lcd->setDrawColor(0);
  m_lcd->drawDisc(cx, cy, centerPinR + 1);
  m_lcd->setDrawColor(1);
  m_lcd->drawDisc(cx, cy, centerPinR);
}
void EmotionDisplay::emotionAngryFireGun()
{
    switch(m_animState) {
    case INIT_ANGRY_LOADGUN: {
        m_animFrameIndex = 0;
        m_animState = SHOW_ANGRY_LOADGUN;
    }
        break;
    case SHOW_ANGRY_LOADGUN: {        
        m_animState = INIT_ANGRY_CHAMBERGUN;
    }
        break;
    case INIT_ANGRY_CHAMBERGUN: {
        m_animFrameIndex = 0;
        m_animState = SHOW_ANGRY_CHAMBERGUN;
    }
        break;
    case SHOW_ANGRY_CHAMBERGUN: {
        if(m_animFrameIndex<=10) {
            m_lcd->clearBuffer();
            m_lcd->setDrawColor(1);
            m_lcd->drawBitmap(9, 7, 110, 50, revolver_uncocked);
        } else if(m_animFrameIndex<=20) {
            m_lcd->clearBuffer();
            m_lcd->setDrawColor(1);
            m_lcd->drawBitmap(9, 7, 110, 50, revolver_cocked);
        } else if(m_animFrameIndex<=30) {
            m_lcd->clearBuffer();
            m_lcd->setDrawColor(1);
            m_lcd->drawBitmap(9, 7, 110, 50, revolver_uncocked);
        } else {
            m_animState = INIT_ANGRY_SHOT1;
        }
    }
        break;
    case INIT_ANGRY_SHOT1: {
        m_animFrameIndex = 0;
        m_emotionParam.curr[EYE_LEFT_X] = EYE_LEFT_CENTER_X;
        m_emotionParam.curr[EYE_LEFT_Y] = EYE_LEFT_CENTER_Y;
        m_emotionParam.curr[EYE_LEFT_W] = EYE_WITH;
        m_emotionParam.curr[EYE_LEFT_H] = EYE_HEIGHT*2/3;
        m_animState = SHOW_ANGRY_SHOT1;
    }
        break;
    case SHOW_ANGRY_SHOT1: {
        if(m_animFrameIndex<=50) {
            m_lcd->clearBuffer();
            // left eye
            m_lcd->setDrawColor(1);
            m_lcd->drawRBox(m_emotionParam.curr[EYE_LEFT_X]- m_emotionParam.curr[EYE_LEFT_W]/2,
                                     m_emotionParam.curr[EYE_LEFT_Y] - m_emotionParam.curr[EYE_LEFT_H]/2,
                                     m_emotionParam.curr[EYE_LEFT_W], m_emotionParam.curr[EYE_LEFT_H],EYE_RADIUS);
            m_lcd->setDrawColor(0);
            m_lcd->drawTriangle(m_emotionParam.curr[EYE_LEFT_X] - m_emotionParam.curr[EYE_LEFT_W]/2 + 2,
                                m_emotionParam.curr[EYE_LEFT_Y] - m_emotionParam.curr[EYE_LEFT_H]/2,
                                m_emotionParam.curr[EYE_LEFT_X] + m_emotionParam.curr[EYE_LEFT_W]/2,
                                m_emotionParam.curr[EYE_LEFT_Y] - m_emotionParam.curr[EYE_LEFT_H]/2,
                                m_emotionParam.curr[EYE_LEFT_X] + m_emotionParam.curr[EYE_LEFT_W]/2,
                                m_emotionParam.curr[EYE_LEFT_Y] + m_emotionParam.curr[EYE_LEFT_H]/2-5);
            drawRevolverCylinder(EYE_RIGHT_CENTER_X,EYE_RIGHT_CENTER_Y,26,0,6);
        } else if(m_animFrameIndex<=60) {
            m_lcd->clearBuffer();
            // left eye
            m_emotionParam.curr[EYE_LEFT_H] = 4;
            m_lcd->setDrawColor(1);
            m_lcd->drawRBox(m_emotionParam.curr[EYE_LEFT_X]- m_emotionParam.curr[EYE_LEFT_W]/2,
                                     m_emotionParam.curr[EYE_LEFT_Y] - m_emotionParam.curr[EYE_LEFT_H]/2,
                                     m_emotionParam.curr[EYE_LEFT_W], m_emotionParam.curr[EYE_LEFT_H],EYE_RADIUS);
            drawRevolverCylinder(EYE_RIGHT_CENTER_X,EYE_RIGHT_CENTER_Y,26,m_animFrameIndex,5);
        } else {
            m_animState = INIT_ANGRY_SHOT2;
        }
    }
        break;
    case INIT_ANGRY_SHOT2: {
        m_animFrameIndex = 0;
        m_emotionParam.curr[EYE_LEFT_X] = EYE_LEFT_CENTER_X;
        m_emotionParam.curr[EYE_LEFT_Y] = EYE_LEFT_CENTER_Y;
        m_emotionParam.curr[EYE_LEFT_W] = EYE_WITH;
        m_emotionParam.curr[EYE_LEFT_H] = EYE_HEIGHT*2/3;
        m_animState = SHOW_ANGRY_SHOT2;
    }
        break;
    case SHOW_ANGRY_SHOT2: {
        if(m_animFrameIndex<=50) {
            m_lcd->clearBuffer();
            // left eye
            m_lcd->setDrawColor(1);
            m_lcd->drawRBox(m_emotionParam.curr[EYE_LEFT_X]- m_emotionParam.curr[EYE_LEFT_W]/2,
                                     m_emotionParam.curr[EYE_LEFT_Y] - m_emotionParam.curr[EYE_LEFT_H]/2,
                                     m_emotionParam.curr[EYE_LEFT_W], m_emotionParam.curr[EYE_LEFT_H],EYE_RADIUS);
            m_lcd->setDrawColor(0);
            m_lcd->drawTriangle(m_emotionParam.curr[EYE_LEFT_X] - m_emotionParam.curr[EYE_LEFT_W]/2 + 2,
                                m_emotionParam.curr[EYE_LEFT_Y] - m_emotionParam.curr[EYE_LEFT_H]/2,
                                m_emotionParam.curr[EYE_LEFT_X] + m_emotionParam.curr[EYE_LEFT_W]/2,
                                m_emotionParam.curr[EYE_LEFT_Y] - m_emotionParam.curr[EYE_LEFT_H]/2,
                                m_emotionParam.curr[EYE_LEFT_X] + m_emotionParam.curr[EYE_LEFT_W]/2,
                                m_emotionParam.curr[EYE_LEFT_Y] + m_emotionParam.curr[EYE_LEFT_H]/2-5);
            drawRevolverCylinder(EYE_RIGHT_CENTER_X,EYE_RIGHT_CENTER_Y,26,60,5);
        } else if(m_animFrameIndex<=60) {
            m_lcd->clearBuffer();
            // left eye
            m_emotionParam.curr[EYE_LEFT_H] = 4;
            m_lcd->setDrawColor(1);
            m_lcd->drawRBox(m_emotionParam.curr[EYE_LEFT_X]- m_emotionParam.curr[EYE_LEFT_W]/2,
                                     m_emotionParam.curr[EYE_LEFT_Y] - m_emotionParam.curr[EYE_LEFT_H]/2,
                                     m_emotionParam.curr[EYE_LEFT_W], m_emotionParam.curr[EYE_LEFT_H],EYE_RADIUS);
            drawRevolverCylinder(EYE_RIGHT_CENTER_X,EYE_RIGHT_CENTER_Y,26,m_animFrameIndex+60,4);
        } else {
            m_animState = INIT_ANGRY_SHOT3;
        }
    }
        break;
    case INIT_ANGRY_SHOT3: {
        m_animFrameIndex = 0;
        m_emotionParam.curr[EYE_LEFT_X] = EYE_LEFT_CENTER_X;
        m_emotionParam.curr[EYE_LEFT_Y] = EYE_LEFT_CENTER_Y;
        m_emotionParam.curr[EYE_LEFT_W] = EYE_WITH;
        m_emotionParam.curr[EYE_LEFT_H] = EYE_HEIGHT*2/3;
        m_animState = SHOW_ANGRY_SHOT3;
    }
        break;
    case SHOW_ANGRY_SHOT3: {
        if(m_animFrameIndex<=50) {
            m_lcd->clearBuffer();
            // left eye
            m_lcd->setDrawColor(1);
            m_lcd->drawRBox(m_emotionParam.curr[EYE_LEFT_X]- m_emotionParam.curr[EYE_LEFT_W]/2,
                                     m_emotionParam.curr[EYE_LEFT_Y] - m_emotionParam.curr[EYE_LEFT_H]/2,
                                     m_emotionParam.curr[EYE_LEFT_W], m_emotionParam.curr[EYE_LEFT_H],EYE_RADIUS);
            m_lcd->setDrawColor(0);
            m_lcd->drawTriangle(m_emotionParam.curr[EYE_LEFT_X] - m_emotionParam.curr[EYE_LEFT_W]/2 + 2,
                                m_emotionParam.curr[EYE_LEFT_Y] - m_emotionParam.curr[EYE_LEFT_H]/2,
                                m_emotionParam.curr[EYE_LEFT_X] + m_emotionParam.curr[EYE_LEFT_W]/2,
                                m_emotionParam.curr[EYE_LEFT_Y] - m_emotionParam.curr[EYE_LEFT_H]/2,
                                m_emotionParam.curr[EYE_LEFT_X] + m_emotionParam.curr[EYE_LEFT_W]/2,
                                m_emotionParam.curr[EYE_LEFT_Y] + m_emotionParam.curr[EYE_LEFT_H]/2-5);
            drawRevolverCylinder(EYE_RIGHT_CENTER_X,EYE_RIGHT_CENTER_Y,26,120,4);
        } else if(m_animFrameIndex<=60) {
            m_lcd->clearBuffer();
            // left eye
            m_emotionParam.curr[EYE_LEFT_H] = 4;
            m_lcd->setDrawColor(1);
            m_lcd->drawRBox(m_emotionParam.curr[EYE_LEFT_X]- m_emotionParam.curr[EYE_LEFT_W]/2,
                                     m_emotionParam.curr[EYE_LEFT_Y] - m_emotionParam.curr[EYE_LEFT_H]/2,
                                     m_emotionParam.curr[EYE_LEFT_W], m_emotionParam.curr[EYE_LEFT_H],EYE_RADIUS);
            drawRevolverCylinder(EYE_RIGHT_CENTER_X,EYE_RIGHT_CENTER_Y,26,m_animFrameIndex+120,3);
        } else {
            m_displayState = DISPLAY_DONE;
        }
    }
        break;
    }
    m_animFrameIndex++;
}

void EmotionDisplay::emotionUpsetShowEyes()
{
    switch(m_animState) {
    case INIT_UPSET_EYE: {
        m_animFrameIndex = 0;
        m_emotionParam.curr[EYE_LEFT_X] = EYE_LEFT_CENTER_X;
        m_emotionParam.curr[EYE_LEFT_Y] = EYE_LEFT_CENTER_Y*4/5;
        m_emotionParam.curr[EYE_LEFT_W] = EYE_WITH;
        m_emotionParam.curr[EYE_LEFT_H] = EYE_HEIGHT*2/3;
        m_emotionParam.curr[EYE_RIGHT_X] = EYE_RIGHT_CENTER_X;
        m_emotionParam.curr[EYE_RIGHT_Y] = EYE_RIGHT_CENTER_Y*4/5;
        m_emotionParam.curr[EYE_RIGHT_W] = EYE_WITH;
        m_emotionParam.curr[EYE_RIGHT_H] = EYE_HEIGHT*2/3;
        m_animState = SHOW_UPSET_EYE;
    }
        break;
    case SHOW_UPSET_EYE: {
        if(m_animFrameIndex >= 30) {
            m_displayState = DISPLAY_DONE;
        }
    }
        break;
    }
    m_lcd->clearBuffer();
    // left eye
    m_lcd->setDrawColor(1);
    m_lcd->drawRBox(m_emotionParam.curr[EYE_LEFT_X]- m_emotionParam.curr[EYE_LEFT_W]/2,
                             m_emotionParam.curr[EYE_LEFT_Y] - m_emotionParam.curr[EYE_LEFT_H]/2,
                             m_emotionParam.curr[EYE_LEFT_W], m_emotionParam.curr[EYE_LEFT_H],EYE_RADIUS);
    m_lcd->setDrawColor(0);
    m_lcd->drawTriangle(m_emotionParam.curr[EYE_LEFT_X] - m_emotionParam.curr[EYE_LEFT_W]/2,
                        m_emotionParam.curr[EYE_LEFT_Y] - m_emotionParam.curr[EYE_LEFT_H]/2,
                        m_emotionParam.curr[EYE_LEFT_X] + m_emotionParam.curr[EYE_LEFT_W]/2,
                        m_emotionParam.curr[EYE_LEFT_Y] - m_emotionParam.curr[EYE_LEFT_H]/2,
                        m_emotionParam.curr[EYE_LEFT_X] - m_emotionParam.curr[EYE_LEFT_W]/2,
                        m_emotionParam.curr[EYE_LEFT_Y] + m_emotionParam.curr[EYE_LEFT_H]/2-5);

    // right eye
    m_lcd->setDrawColor(1);
    m_lcd->drawRBox(m_emotionParam.curr[EYE_RIGHT_X] - m_emotionParam.curr[EYE_RIGHT_W]/2,
                             m_emotionParam.curr[EYE_RIGHT_Y] - m_emotionParam.curr[EYE_RIGHT_H]/2,
                             m_emotionParam.curr[EYE_RIGHT_W], m_emotionParam.curr[EYE_RIGHT_H],EYE_RADIUS);
    m_lcd->setDrawColor(0);
    m_lcd->drawTriangle(m_emotionParam.curr[EYE_RIGHT_X] + m_emotionParam.curr[EYE_RIGHT_W]/2,
                        m_emotionParam.curr[EYE_RIGHT_Y] - m_emotionParam.curr[EYE_RIGHT_H]/2,
                        m_emotionParam.curr[EYE_RIGHT_X] - m_emotionParam.curr[EYE_RIGHT_W]/2,
                        m_emotionParam.curr[EYE_RIGHT_Y] - m_emotionParam.curr[EYE_RIGHT_H]/2,
                        m_emotionParam.curr[EYE_RIGHT_X] + m_emotionParam.curr[EYE_RIGHT_W]/2,
                        m_emotionParam.curr[EYE_RIGHT_Y] + m_emotionParam.curr[EYE_RIGHT_H]/2-5);
    m_animFrameIndex++;
}

void EmotionDisplay::emotionUpsetShowMouth()
{
    switch(m_animState) {
    case INIT_UPSET_MOUTH: {
        m_animFrameIndex = 0;
        m_emotionParam.curr[EYE_LEFT_X] = EYE_LEFT_CENTER_X;
        m_emotionParam.curr[EYE_LEFT_Y] = EYE_LEFT_CENTER_Y*3/5;
        m_emotionParam.curr[EYE_LEFT_W] = EYE_WITH;
        m_emotionParam.curr[EYE_LEFT_H] = EYE_HEIGHT*2/3;
        m_emotionParam.curr[EYE_RIGHT_X] = EYE_RIGHT_CENTER_X;
        m_emotionParam.curr[EYE_RIGHT_Y] = EYE_RIGHT_CENTER_Y*3/5;
        m_emotionParam.curr[EYE_RIGHT_W] = EYE_WITH;
        m_emotionParam.curr[EYE_RIGHT_H] = EYE_HEIGHT*2/3;
        m_emotionParam.curr[MOUTH_X] = MOUTH_CENTER_X;
        m_emotionParam.curr[MOUTH_Y] = MOUTH_CENTER_Y+10;
        m_emotionParam.curr[MOUTH_W] = MOUTH_WIDTH*3/5;
        m_emotionParam.curr[MOUTH_H] = MOUTH_HEIGHT/2;
        m_animState = SHOW_UPSET_MOUTH;
    }
        break;
    case SHOW_UPSET_MOUTH: {
        if(m_animFrameIndex >= 30) {
            m_displayState = DISPLAY_DONE;
        }
    }
        break;
    }
    m_lcd->clearBuffer();
    // left eye
    m_lcd->setDrawColor(1);
    m_lcd->drawRBox(m_emotionParam.curr[EYE_LEFT_X]- m_emotionParam.curr[EYE_LEFT_W]/2,
                             m_emotionParam.curr[EYE_LEFT_Y] - m_emotionParam.curr[EYE_LEFT_H]/2,
                             m_emotionParam.curr[EYE_LEFT_W], m_emotionParam.curr[EYE_LEFT_H],EYE_RADIUS);
    m_lcd->setDrawColor(0);
    m_lcd->drawTriangle(m_emotionParam.curr[EYE_LEFT_X] - m_emotionParam.curr[EYE_LEFT_W]/2,
                        m_emotionParam.curr[EYE_LEFT_Y] - m_emotionParam.curr[EYE_LEFT_H]/2,
                        m_emotionParam.curr[EYE_LEFT_X] + m_emotionParam.curr[EYE_LEFT_W]/2,
                        m_emotionParam.curr[EYE_LEFT_Y] - m_emotionParam.curr[EYE_LEFT_H]/2,
                        m_emotionParam.curr[EYE_LEFT_X] - m_emotionParam.curr[EYE_LEFT_W]/2,
                        m_emotionParam.curr[EYE_LEFT_Y] + m_emotionParam.curr[EYE_LEFT_H]/2-5);

    // right eye
    m_lcd->setDrawColor(1);
    m_lcd->drawRBox(m_emotionParam.curr[EYE_RIGHT_X] - m_emotionParam.curr[EYE_RIGHT_W]/2,
                             m_emotionParam.curr[EYE_RIGHT_Y] - m_emotionParam.curr[EYE_RIGHT_H]/2,
                             m_emotionParam.curr[EYE_RIGHT_W], m_emotionParam.curr[EYE_RIGHT_H],EYE_RADIUS);
    m_lcd->setDrawColor(0);
    m_lcd->drawTriangle(m_emotionParam.curr[EYE_RIGHT_X] + m_emotionParam.curr[EYE_RIGHT_W]/2,
                        m_emotionParam.curr[EYE_RIGHT_Y] - m_emotionParam.curr[EYE_RIGHT_H]/2,
                        m_emotionParam.curr[EYE_RIGHT_X] - m_emotionParam.curr[EYE_RIGHT_W]/2,
                        m_emotionParam.curr[EYE_RIGHT_Y] - m_emotionParam.curr[EYE_RIGHT_H]/2,
                        m_emotionParam.curr[EYE_RIGHT_X] + m_emotionParam.curr[EYE_RIGHT_W]/2,
                        m_emotionParam.curr[EYE_RIGHT_Y] + m_emotionParam.curr[EYE_RIGHT_H]/2-5);

    // mouth
    m_lcd->setDrawColor(1);
    m_lcd->drawFilledEllipse(m_emotionParam.curr[MOUTH_X],
                             m_emotionParam.curr[MOUTH_Y],
                             m_emotionParam.curr[MOUTH_W]/2, m_emotionParam.curr[MOUTH_H]/2);
    m_lcd->setDrawColor(0);
    m_lcd->drawBox(m_emotionParam.curr[MOUTH_X]-m_emotionParam.curr[MOUTH_W]/2,
                             m_emotionParam.curr[MOUTH_Y]+5,
                             m_emotionParam.curr[MOUTH_W], m_emotionParam.curr[MOUTH_H]);
    m_lcd->setDrawColor(0);
    int numTeeth = 4;
    for(int i=1; i< numTeeth; i++) {
        m_lcd->drawLine(m_emotionParam.curr[MOUTH_X] - m_emotionParam.curr[MOUTH_W]/2 +
                            i*m_emotionParam.curr[MOUTH_W]/numTeeth,
                        m_emotionParam.curr[MOUTH_Y] - m_emotionParam.curr[MOUTH_H]/2,
                        m_emotionParam.curr[MOUTH_X] - m_emotionParam.curr[MOUTH_W]/2 +
                            i*m_emotionParam.curr[MOUTH_W]/numTeeth,
                        m_emotionParam.curr[MOUTH_Y] + m_emotionParam.curr[MOUTH_H]/2);
    }
    m_animFrameIndex++;
}

void EmotionDisplay::emotionUpsetCry()
{
    switch(m_animState) {
    case INIT_UPSET_CRY: {
        m_animFrameIndex = 0;
        m_emotionParam.curr[EYE_LEFT_X] = EYE_LEFT_CENTER_X;
        m_emotionParam.curr[EYE_LEFT_Y] = EYE_LEFT_CENTER_Y;
        m_emotionParam.curr[EYE_LEFT_W] = EYE_WITH*2/3;
        m_emotionParam.curr[EYE_LEFT_H] = EYE_HEIGHT;
        m_emotionParam.curr[EYE_RIGHT_X] = EYE_RIGHT_CENTER_X;
        m_emotionParam.curr[EYE_RIGHT_Y] = EYE_RIGHT_CENTER_Y;
        m_emotionParam.curr[EYE_RIGHT_W] = EYE_WITH*2/3;
        m_emotionParam.curr[EYE_RIGHT_H] = EYE_HEIGHT;
        m_emotionParam.curr[MOUTH_X] = MOUTH_CENTER_X;
        m_emotionParam.curr[MOUTH_Y] = MOUTH_CENTER_Y;
        m_emotionParam.curr[MOUTH_W] = MOUTH_WIDTH*4/5;
        m_emotionParam.curr[MOUTH_H] = MOUTH_HEIGHT*4/5;
        m_animState = SHOW_UPSET_CRY;
    }
        break;
    case SHOW_UPSET_CRY: {
        if(m_animFrameIndex >= 30) {
            m_displayState = DISPLAY_DONE;
        }
    }
        break;
    }
    m_lcd->clearBuffer();
    // left eye
    m_lcd->setDrawColor(1);
    m_lcd->drawBox(m_emotionParam.curr[EYE_LEFT_X]- m_emotionParam.curr[EYE_LEFT_W]/2,
                             m_emotionParam.curr[EYE_LEFT_Y] - m_emotionParam.curr[EYE_LEFT_H]/2,
                             m_emotionParam.curr[EYE_LEFT_W], 2);
    m_lcd->drawBox(m_emotionParam.curr[EYE_LEFT_X]- m_emotionParam.curr[EYE_LEFT_W]/8,
                             m_emotionParam.curr[EYE_LEFT_Y] - m_emotionParam.curr[EYE_LEFT_H]/2+2,
                             m_emotionParam.curr[EYE_LEFT_W]/4, m_emotionParam.curr[EYE_LEFT_H]/2-2);

    // right eye
    m_lcd->setDrawColor(1);
    m_lcd->drawBox(m_emotionParam.curr[EYE_RIGHT_X]- m_emotionParam.curr[EYE_RIGHT_W]/2,
                             m_emotionParam.curr[EYE_RIGHT_Y] - m_emotionParam.curr[EYE_RIGHT_H]/2,
                             m_emotionParam.curr[EYE_RIGHT_W], 2);
    m_lcd->drawBox(m_emotionParam.curr[EYE_RIGHT_X]- m_emotionParam.curr[EYE_RIGHT_W]/8,
                             m_emotionParam.curr[EYE_RIGHT_Y] - m_emotionParam.curr[EYE_RIGHT_H]/2+2,
                             m_emotionParam.curr[EYE_RIGHT_W]/4, m_emotionParam.curr[EYE_RIGHT_H]/2-2);

    // mouth
    m_lcd->setDrawColor(1);
//    m_lcd->drawDisc(m_emotionParam.curr[MOUTH_X]-15,
//                             m_emotionParam.curr[MOUTH_Y],
//                             m_emotionParam.curr[MOUTH_W]/6);
//    m_lcd->drawDisc(m_emotionParam.curr[MOUTH_X]+15,
//                             m_emotionParam.curr[MOUTH_Y],
//                             m_emotionParam.curr[MOUTH_W]/6);
    m_lcd->drawRBox(m_emotionParam.curr[MOUTH_X]-m_emotionParam.curr[MOUTH_W]/2,
                   m_emotionParam.curr[MOUTH_Y]-m_emotionParam.curr[MOUTH_H]/2,
                   m_emotionParam.curr[MOUTH_W],m_emotionParam.curr[MOUTH_H],MOUTH_RADIUS);
    m_animFrameIndex++;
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
//        m_lcd->drawFilledEllipse(m_emotionParam.curr[EYE_LEFT_X],
//                                 m_emotionParam.curr[EYE_LEFT_Y],
//                                 m_emotionParam.curr[EYE_LEFT_W] / 2, m_emotionParam.curr[EYE_LEFT_H] / 2);
//        // right eye
//        m_lcd->setDrawColor(1);
//        m_lcd->drawFilledEllipse(m_emotionParam.curr[EYE_RIGHT_X],
//                                 m_emotionParam.curr[EYE_RIGHT_Y],
//                                 m_emotionParam.curr[EYE_RIGHT_W] / 2, m_emotionParam.curr[EYE_RIGHT_H] / 2);
//    }
//        break;
//    case EMOTION_HAPPY: {
//        // left eye
//        m_lcd->setDrawColor(1);
//        m_lcd->drawArc(m_emotionParam.curr[EYE_LEFT_X],
//                                 m_emotionParam.curr[EYE_LEFT_Y] + m_emotionParam.curr[EYE_LEFT_W],
//                                 20,150,30);
//        // right eye
//        m_lcd->setDrawColor(1);
//        m_lcd->drawArc(m_emotionParam.curr[EYE_RIGHT_X],
//                                 m_emotionParam.curr[EYE_RIGHT_Y] + m_emotionParam.curr[EYE_RIGHT_W],
//                                 20,150,30);

//        // mouth
//        m_lcd->setDrawColor(1);
//        m_lcd->drawFilledEllipse(m_emotionParam.curr[MOUTH_X],
//                                 m_emotionParam.curr[MOUTH_Y],
//                                 m_emotionParam.curr[MOUTH_W]/2,
//                                 m_emotionParam.curr[MOUTH_H]/2);

//        m_lcd->setDrawColor(0);
//        m_lcd->drawFilledEllipse(m_emotionParam.curr[MOUTH_X],
//                                 m_emotionParam.curr[MOUTH_Y]
//                                    - m_emotionParam.curr[MOUTH_H]/2
//                                    - m_emotionParam.curr[MOUTH_H]/10,
//                                 m_emotionParam.curr[MOUTH_W]/2,
//                                 m_emotionParam.curr[MOUTH_H]/2);
//    }
//        break;
//    case EMOTION_ANGRY: {
//        // left eye
//        {
//            m_lcd->setDrawColor(1);
//            m_lcd->drawFilledEllipse(m_emotionParam.curr[EYE_LEFT_X],
//                                     m_emotionParam.curr[EYE_LEFT_Y],
//                                     m_emotionParam.curr[EYE_LEFT_W] / 2, m_emotionParam.curr[EYE_LEFT_H] / 2);
//            // Left eye brow cut at top (rectangle from top triangle vertices)
//            int absLidAngle = abs(m_emotionParam.curr[EYE_LEFT_LID_ANGLE]);
//            int distanceLidToBrowCutBottom = (int)((double)(m_emotionParam.curr[EYE_LEFT_W] / 2) *
//                                                   tan(M_PI / 180.0f * absLidAngle));
//            m_lcd->drawBox(m_emotionParam.curr[EYE_LEFT_X] - m_emotionParam.curr[EYE_LEFT_W]/2,
//                           m_emotionParam.curr[EYE_LEFT_Y] - m_emotionParam.curr[EYE_LEFT_H]/2,
//                           m_emotionParam.curr[EYE_LEFT_W],
//                           m_emotionParam.curr[EYE_LEFT_LID_Y]-
//                                distanceLidToBrowCutBottom);
//            // Left eye brow cut (slants down toward the nose)
//            m_lcd->drawTriangle(m_emotionParam.curr[EYE_LEFT_X] - m_emotionParam.curr[EYE_LEFT_W]/2,
//                                    m_emotionParam.curr[EYE_LEFT_Y] - m_emotionParam.curr[EYE_LEFT_H]/2 +
//                                    m_emotionParam.curr[EYE_LEFT_LID_Y] - distanceLidToBrowCutBottom,   // top-left
//                                m_emotionParam.curr[EYE_LEFT_X] + m_emotionParam.curr[EYE_LEFT_W]/2 ,
//                                    m_emotionParam.curr[EYE_LEFT_Y] - m_emotionParam.curr[EYE_LEFT_H]/2 +
//                                    m_emotionParam.curr[EYE_LEFT_LID_Y] - distanceLidToBrowCutBottom,   // top-righti
//                                m_emotionParam.curr[EYE_LEFT_X] - m_emotionParam.curr[EYE_LEFT_W]/2 +
//                                    (m_emotionParam.curr[EYE_LEFT_LID_ANGLE] > 0 ? m_emotionParam.curr[EYE_LEFT_W]:0),
//                                    m_emotionParam.curr[EYE_LEFT_Y] - m_emotionParam.curr[EYE_LEFT_H]/2 +
//                                    m_emotionParam.curr[EYE_LEFT_LID_Y] + distanceLidToBrowCutBottom);   // inner-bottom
//        }
//        // right eye
//        {
//            m_lcd->setDrawColor(1);
//            m_lcd->drawFilledEllipse(m_emotionParam.curr[EYE_RIGHT_X],
//                                     m_emotionParam.curr[EYE_RIGHT_Y],
//                                     m_emotionParam.curr[EYE_RIGHT_W] / 2, m_emotionParam.curr[EYE_RIGHT_H] / 2);
//            m_lcd->setDrawColor(0);

//            // Left eye brow cut at top (rectangle from top triangle vertices)
//            int absLidAngle = abs(m_emotionParam.curr[EYE_RIGHT_LID_ANGLE]);
//            int distanceLidToBrowCutBottom = (int)((double)(m_emotionParam.curr[EYE_RIGHT_W] / 2) *
//                                                   tan(M_PI / 180.0f * absLidAngle));
//            m_lcd->drawBox(m_emotionParam.curr[EYE_RIGHT_X] - m_emotionParam.curr[EYE_RIGHT_W]/2,
//                           m_emotionParam.curr[EYE_RIGHT_Y] - m_emotionParam.curr[EYE_RIGHT_H]/2,
//                           m_emotionParam.curr[EYE_RIGHT_W],
//                           m_emotionParam.curr[EYE_RIGHT_LID_Y]-
//                                distanceLidToBrowCutBottom);
//            // Left eye brow cut (slants down toward the nose)
//            m_lcd->drawTriangle(m_emotionParam.curr[EYE_RIGHT_X] - m_emotionParam.curr[EYE_RIGHT_W]/2,
//                                    m_emotionParam.curr[EYE_RIGHT_Y] - m_emotionParam.curr[EYE_RIGHT_H]/2 +
//                                    m_emotionParam.curr[EYE_RIGHT_LID_Y] - distanceLidToBrowCutBottom,   // top-left
//                                m_emotionParam.curr[EYE_RIGHT_X] + m_emotionParam.curr[EYE_RIGHT_W]/2 ,
//                                    m_emotionParam.curr[EYE_RIGHT_Y] - m_emotionParam.curr[EYE_RIGHT_H]/2 +
//                                    m_emotionParam.curr[EYE_RIGHT_LID_Y] - distanceLidToBrowCutBottom,   // top-righti
//                                m_emotionParam.curr[EYE_RIGHT_X] - m_emotionParam.curr[EYE_RIGHT_W]/2 +
//                                    (m_emotionParam.curr[EYE_RIGHT_LID_ANGLE] > 0 ? m_emotionParam.curr[EYE_RIGHT_W]:0),
//                                    m_emotionParam.curr[EYE_RIGHT_Y] - m_emotionParam.curr[EYE_RIGHT_H]/2 +
//                                    m_emotionParam.curr[EYE_RIGHT_LID_Y] + distanceLidToBrowCutBottom);   // inner-bottom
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
//    m_lcd->drawFilledEllipse(m_emotionParam.curr[EYE_RIGHT_X],
//                             m_emotionParam.curr[EYE_RIGHT_Y],
//                             m_emotionParam.curr[EYE_RIGHT_W] / 2, m_emotionParam.curr[EYE_RIGHT_H] / 2);

//    // 2. Carve out the angry eyebrows using Color 0 (Erase)
//    // This requires the drawTriangle() method added earlier
//    m_lcd->setDrawColor(0);

//    // Left eye brow cut at top (rectangle from top triangle vertices)
//    int absLidAngle = abs(m_emotionParam.curr[EYE_RIGHT_LID_ANGLE]);
//    int distanceLidToBrowCutBottom = (int)((double)(m_emotionParam.curr[EYE_RIGHT_W] / 2) *
//                                           tan(M_PI / 180.0f * absLidAngle));
//    m_lcd->drawBox(m_emotionParam.curr[EYE_RIGHT_X] - m_emotionParam.curr[EYE_RIGHT_W]/2,
//                   m_emotionParam.curr[EYE_RIGHT_Y] - m_emotionParam.curr[EYE_RIGHT_H]/2,
//                   m_emotionParam.curr[EYE_RIGHT_W],
//                   m_emotionParam.curr[EYE_RIGHT_LID_Y]-
//                        distanceLidToBrowCutBottom);
//    // Left eye brow cut (slants down toward the nose)
//    m_lcd->drawTriangle(m_emotionParam.curr[EYE_RIGHT_X] - m_emotionParam.curr[EYE_RIGHT_W]/2,
//                            m_emotionParam.curr[EYE_RIGHT_Y] - m_emotionParam.curr[EYE_RIGHT_H]/2 +
//                            m_emotionParam.curr[EYE_RIGHT_LID_Y] - distanceLidToBrowCutBottom,   // top-left
//                        m_emotionParam.curr[EYE_RIGHT_X] + m_emotionParam.curr[EYE_RIGHT_W]/2 ,
//                            m_emotionParam.curr[EYE_RIGHT_Y] - m_emotionParam.curr[EYE_RIGHT_H]/2 +
//                            m_emotionParam.curr[EYE_RIGHT_LID_Y] - distanceLidToBrowCutBottom,   // top-righti
//                        m_emotionParam.curr[EYE_RIGHT_X] - m_emotionParam.curr[EYE_RIGHT_W]/2 +
//                            (m_emotionParam.curr[EYE_RIGHT_LID_ANGLE] > 0 ? m_emotionParam.curr[EYE_RIGHT_W]:0),
//                            m_emotionParam.curr[EYE_RIGHT_Y] - m_emotionParam.curr[EYE_RIGHT_H]/2 +
//                            m_emotionParam.curr[EYE_RIGHT_LID_Y] + distanceLidToBrowCutBottom);   // inner-bottom
//}

//void EmotionDisplay::drawMouth()
//{
//    m_lcd->setDrawColor(1);
//    m_lcd->drawFilledEllipse(m_emotionParam.curr[MOUTH_X],
//                             m_emotionParam.curr[MOUTH_Y],
//                             m_emotionParam.curr[MOUTH_W]/2,
//                             m_emotionParam.curr[MOUTH_H]/2);

//    m_lcd->setDrawColor(0);
//    m_lcd->drawFilledEllipse(m_emotionParam.curr[MOUTH_X],
//                             m_emotionParam.curr[MOUTH_Y]
//                                - m_emotionParam.curr[MOUTH_H]/2
//                                - m_emotionParam.curr[MOUTH_H]/10,
//                             m_emotionParam.curr[MOUTH_W]/2,
//                             m_emotionParam.curr[MOUTH_H]/2);
//    m_lcd->setDrawColor(1);
//    m_lcd->drawArc(m_emotionParam.curr[MOUTH_X]+15,
//                   m_emotionParam.curr[MOUTH_Y]+m_emotionParam.curr[MOUTH_H]/2,10,180,0,true);
//    m_lcd->drawArc(m_emotionParam.curr[MOUTH_X]+m_emotionParam.curr[MOUTH_W]-15,
//                   m_emotionParam.curr[MOUTH_Y]+m_emotionParam.curr[MOUTH_H]/2,10,180,0,true);
//}

