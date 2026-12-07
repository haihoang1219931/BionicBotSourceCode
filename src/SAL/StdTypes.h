#ifndef STDTYPES_H
#define STDTYPES_H

#include <stdio.h>

#define MAX_COMMAND_LENGTH 256
#if defined(__linux__) || defined(_WIN32)
 #ifndef _UINT8_T_DECLARED
 #define _UINT8_T_DECLARED
 typedef unsigned char uint8_t;
 #endif

 #ifndef _UINT16_T_DECLARED
 #define _UINT16_T_DECLARED
 typedef unsigned short uint16_t;
 #endif

 #ifndef _UINT32_T_DECLARED
 #define _UINT32_T_DECLARED
 typedef unsigned int uint32_t;
 #endif
#endif
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define MOTION_INIT_VALUE 0

typedef enum {
    EMOTION_AUTO,
    EMOTION_TEST_BOT,
    EMOTION_TEST_DISPLAY,
} EMOTION_MODE;

typedef enum {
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
    MAX_FACE_PARAM,
} FACE_PARAM;

typedef enum {
    MOUTH_WIDTH,
    MOUTH_HEIGHT,
    HEAD_ANGLE,
    BODY_ANGLE,
    ARM_LEFT_ANGLE,
    ARM_RIGHT_ANGLE,
    MAX_BODY_PARAM,
} BODY_PARAM;

typedef enum {
    IMU_AX,
    IMU_AY,
    IMU_AZ,
    IMU_GX,
    IMU_GY,
    IMU_GZ,
    MAX_IMU_PARAM
} IMU_PARAM;

typedef enum {
    IMU_NOMAL,
    IMU_SHOCK
}IMU_STATE;

typedef enum {
    BUTTON_NOMAL,
    BUTTON_PRESS,
    BUTTON_HOLD,
}BUTTON_STATE;

typedef enum {
    EMOTION_STARTUP_1_LOGO,
    EMOTION_NORMAL_1_THICK_EYES,
    EMOTION_NORMAL_2_THIN_EYES,
    EMOTION_HAPPY_1_SMILE,
    EMOTION_HAPPY_2_NOMAL_LAUGH,
    EMOTION_HAPPY_3_EXTREME_LAUGH,
    EMOTION_ANGRY_1_SHOW_EYES,
    EMOTION_ANGRY_2_SHOW_TEETH,
    EMOTION_ANGRY_3_FIRE_GUN,
    EMOTION_UPSET_1_SHOW_EYES,
    EMOTION_UPSET_2_SHOW_MOUTH,
    EMOTION_UPSET_3_CRY,
    MAX_EMOTION
} EMOTION;

typedef enum {
    INIT_STARTUP,
    SHOW_STARTUP
} EMOTION_STARTUP_STATE;

typedef enum {
    INIT_NORMAL_EYE,
    SHOW_NORMAL_EYE,
    INIT_LOOK_LEFT,
    SHOW_LOOK_LEFT,
    INIT_LOOK_RIGHT,
    SHOW_LOOK_RIGHT,
    INIT_NOMAL_RETURN,
    SHOW_NOMAL_RETURN,
} EMOTION_NOMAL_THICK_STATE;

typedef enum {
    INIT_THIN_EYE,
    SHOW_THIN_EYE,
    INIT_THIN_EYE_BLINK,
    SHOW_THIN_EYE_BLINK,
    INIT_THIN_RETURN,
    SHOW_THIN_RETURN,
} EMOTION_NOMAL_THIN_STATE;

typedef enum {
    INIT_HAPPY_SMILE,
    SHOW_HAPPY_SMILE,
} EMOTION_HAPPY_SMILE_STATE;

typedef enum {
    INIT_HAPPY_LAUGH,
    SHOW_HAPPY_LAUGH,
} EMOTION_HAPPY_LAUGH_STATE;

typedef enum {
    INIT_HAPPY_EX_LAUGH,
    SHOW_HAPPY_EX_LAUGH,
} EMOTION_HAPPY_EX_LAUGH_STATE;

typedef enum {
    INIT_ANGRY_EYES,
    SHOW_ANGRY_EYES,
} EMOTION_ANGRY_SHOW_EYES_STATE;

typedef enum {
    INIT_ANGRY_TEETH,
    SHOW_ANGRY_TEETH,
} EMOTION_ANGRY_SHOW_TEETH_STATE;

typedef enum {
    INIT_ANGRY_LOADGUN,
    SHOW_ANGRY_LOADGUN,
    INIT_ANGRY_CHAMBERGUN,
    SHOW_ANGRY_CHAMBERGUN,
    INIT_ANGRY_SHOT1,
    SHOW_ANGRY_SHOT1,
    INIT_ANGRY_SHOT2,
    SHOW_ANGRY_SHOT2,
    INIT_ANGRY_SHOT3,
    SHOW_ANGRY_SHOT3,
} EMOTION_ANGRY_FIRE_GUN_STATE;

typedef enum {
    INIT_UPSET_EYE,
    SHOW_UPSET_EYE,
} EMOTION_UPSET_SHOW_EYES_STATE;

typedef enum {
    INIT_UPSET_MOUTH,
    SHOW_UPSET_MOUTH,
} EMOTION_UPSET_SHOW_MOUTH_STATE;

typedef enum {
    INIT_UPSET_CRY,
    SHOW_UPSET_CRY,
} EMOTION_UPSET_CRY_STATE;

typedef enum {
    EMOTION_TASK_INIT,
    EMOTION_TASK_PENDING,
    EMOTION_TASK_DONE,
} EMOTION_STATE;

typedef enum {
    MOTION_IDLE,
    MOTION_INIT,
    MOTION_INPROGRESS,
    MOTION_DONE,
} MOTION_STATE;

typedef enum {
    DISPLAY_IDLE,
    DISPLAY_INIT,
    DISPLAY_MOVE,
    DISPLAY_DELAY,
    DISPLAY_DONE,
} DISPLAY_STATE;

typedef enum {
    AUDIO_PLAYER_IDLE,
    AUDIO_PLAYER_INIT,
    AUDIO_PLAYER_INPROGRESS,
    AUDIO_PLAYER_DONE,
} AUDIO_PLAYER_STATE;

typedef enum {
    MOTOR_HEAD,
    MOTOR_BODY,
    MOTOR_ARM_LEFT,
    MOTOR_ARM_RIGHT,
    MAX_MOTOR
} MOTOR;

typedef enum {
    EYE_LEFT,
    EYE_RIGHT,
    MAX_EYE
} EYE;

typedef enum {
    IMU_HEAD,
    MAX_IMU
} IMU;

typedef enum {
    TOUCH_HEAD,
    TOUCH_BELLY,
    TOUCH_BACK,
    BUTTON_HEART,
    MAX_TOUCH
} TOUCH;

typedef struct {
    int ax;
    int ay;
    int az;
    int gx;
    int gy;
    int gz;
} ImuParam;

typedef struct {
    int currentAngle;
    int startAngle;
    int targetAngle;
    int progress;
    int speed;
} ServoParam;

typedef struct {
    int x;
    int y;
    int width;
    int height;
} DisplayParam;

typedef struct {
    char audioFile[128];
} AudioParam;

typedef struct {
    int frameIndexCurr[MAX_FACE_PARAM];
    int frameCount[MAX_FACE_PARAM];
    int start[MAX_FACE_PARAM];
    int curr[MAX_FACE_PARAM];
    int target[MAX_FACE_PARAM];
    int dParam[MAX_FACE_PARAM];
} FaceParam;

typedef struct {
    int frameIndexStart[MAX_FACE_PARAM];
    int frameIndexCurr[MAX_FACE_PARAM];
    int frameIndexStop[MAX_FACE_PARAM];
    int start[MAX_BODY_PARAM];
    int curr[MAX_BODY_PARAM];
    int target[MAX_BODY_PARAM];
    int dParam[MAX_BODY_PARAM];
} BodyParam;

typedef struct {
    EMOTION emotion;
    int animTime;
} EmotionParam;
#endif // STDTYPES_H
