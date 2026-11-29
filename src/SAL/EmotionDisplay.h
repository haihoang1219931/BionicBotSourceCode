#ifndef EMOTIONDISPLAY_H
#define EMOTIONDISPLAY_H
#include "StdTypes.h"

class ApplicationController;
class LCDLibrary;
class EmotionDisplay
{
public:
    EmotionDisplay(ApplicationController* app, int width, int height);
    void setEmotionTarget(EMOTION emotion);
    void setState(DISPLAY_STATE state);
    void setFaceParam(FACE_PARAM param, int value);
    DISPLAY_STATE currentState();
    void displayMainFuntion();
    int getScreenWidth();
    int getScreenHeight();
    unsigned char* getScreenData();

private:
    float easeInQuad(float t);
    float easeInCubic(float t);
    void drawRevolverCylinder(int cx, int cy, int radius, float angleDeg, int numBullets);
    void initEmotionTarget(FACE_PARAM param);
    void updateEmotionPos(FACE_PARAM param);
    void drawEmotion();
    bool isEmotionReachTarget(FACE_PARAM param);
    void emotionShowLogoLoop();
    void emotionNormalThickEyes();
    void emotionNormalThinEyes();
    void emotionHappySmile();
    void emotionHappyNormalLaugh();
    void emotionHappyExtremeLaugh();
    void emotionAngryShowEyes();
    void emotionAngryShowTeeth();
    void emotionAngryFireGun();
    void emotionUpsetShowEyes();
    void emotionUpsetShowMouth();
    void emotionUpsetCry();

    unsigned char m_frameData[9600]; // 320x240 bit
    LCDLibrary* m_lcd;
    int m_width;
    int m_height;
    DisplayParam m_currentParam;
    DISPLAY_STATE m_displayState;
    int m_animFrameIndex;
    EMOTION m_emotion;
    int m_animTime;
    int m_animState;
    FaceParam m_emotionParam;
    ApplicationController* m_app;
};

#endif // EMOTIONDISPLAY_H
