#ifndef APPLICATIONESP_H
#define APPLICATIONESP_H

#include "ApplicationController.h"
#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "driver/i2s_std.h"
#include "driver/ledc.h"
#include "esp_audio_simple_dec.h"
#include "esp_lcd_panel_ops.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

class ApplicationESP : public ApplicationController {
public:
    using StringList = std::vector<std::string>;

    ApplicationESP();
    virtual ~ApplicationESP();

    // Overrides from ApplicationController
    void initRobot() override;
    int printf(const char *fmt, ...) override;
    void msleep(int millis) override;
    long getSystemTime() override;
    void enableHardwareTimer(bool enable) override;
    void enableMotor(MOTOR motorID, bool enable) override;
    void setMotorAngle(MOTOR motorID, int angle) override;
    bool isButtonPressed(TOUCH touchID) override;
    bool getImuParam(IMU imuID, float* paramArray) override;

    // Audio Hardware & Decoder Overrides
    bool startAudioFile(const char* filePath) override;
    int stepAudioDecode() override;
    void stopAudioFile() override;

    // Playlist & Playback Helpers
    bool isAudioPlaying() const { return m_isPlaying.load(); }
    StringList getAudioFiles(const char* dirPath = "/sdcard");
    void playAllAudioFiles(const char* dirPath = "/sdcard", int delayBetweenMs = 300);

    // Non-Fatal Error Log Accessors
    void recordError(const char *fmt, ...);
    StringList getErrorLogs() const;
    std::string getLastError() const;
    bool hasErrors() const;
    void clearErrorLogs();

    void renderOled();

private:
    // Hardware Initializers (Non-fatal: log errors and keep running)
    bool initOled();
    bool initServos();
    bool initSdCard();
    bool initAudioI2s();
    bool initMPU6050();
    void initTouchSensors();
    void updateI2sClock(uint32_t sampleRate, uint8_t channels);
    uint32_t angleToDuty(int angle) const;

    // FreeRTOS Task Entry Points (must be static in C++)
    static void controlTask60Hz(void *arg); // Core 1, Priority 6 (60 Hz Logic, Motion, Input)
    static void imuPollTask(void *arg);     // Core 1, Priority 5 (100 Hz I2C_NUM_1)
    static void oledRenderTask(void *arg);  // Core 1, Priority 2 (~30 FPS I2C_NUM_0)
    static void audioDecodeTask(void *arg); // Core 0, Priority 5 (SD + MP3 + I2S DMA)

    bool m_rotate180;
    std::atomic<bool> m_tasksRunning{false};
    std::atomic<bool> m_logicTimerEnabled{true};
    std::atomic<bool> m_isPlaying{false};

    // Task Handles
    TaskHandle_t m_controlTaskHandle = nullptr;
    TaskHandle_t m_imuTaskHandle     = nullptr;
    TaskHandle_t m_oledTaskHandle    = nullptr;
    TaskHandle_t m_audioTaskHandle   = nullptr;

    // OLED State (I2C_NUM_0)
    esp_lcd_panel_handle_t m_panelHandle = nullptr;
    uint8_t m_ssd1306Buffer[128 * 64 / 8]{};

    // IMU State (I2C_NUM_1)
    i2c_master_dev_handle_t m_mpuHandle = nullptr;
    float m_cachedImu[3] = {0.0f, 0.0f, 1.0f};
    portMUX_TYPE m_imuSpinlock = portMUX_INITIALIZER_UNLOCKED;

    // Servo State (LEDC Hardware PWM)
    bool m_servosReady = false;
    int m_lastServoAngles[MAX_MOTOR]{};
    portMUX_TYPE m_servoSpinlock = portMUX_INITIALIZER_UNLOCKED;

    // ESP32 Audio & SD Card State (Core 0)
    SemaphoreHandle_t m_audioMutex = nullptr;
    i2s_chan_handle_t m_i2sTxHandle = nullptr;
    esp_audio_simple_dec_handle_t m_decHandle = nullptr;
    FILE* m_audioFile = nullptr;
    uint8_t* m_audioInBuf = nullptr;
    uint8_t* m_audioOutBuf = nullptr;
    size_t m_audioInBufSize = 16384;
    size_t m_audioOutBufSize = 8192;
    size_t m_audioInBytesLeft = 0;
    size_t m_audioInOffset = 0;
    int m_consecutiveDecodeErrors = 0;
    bool m_sdCardMounted = false;
    bool m_i2sConfigured = false;
    bool m_audioEof = false;

    // Stored Runtime Error Log (Thread-Safe)
    mutable SemaphoreHandle_t m_errorMutex = nullptr;
    StringList m_errorLog;
    static constexpr size_t MAX_ERROR_LOG_ENTRIES = 50;
    static constexpr int MAX_CONSECUTIVE_DECODE_ERRORS = 25;

    static constexpr const char *TAG = "ApplicationESP";
};

#endif // APPLICATIONESP_H
