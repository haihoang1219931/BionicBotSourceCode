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
#include "freertos/task.h"
#include <cstdint>
#include <cstdio>

class ApplicationESP : public ApplicationController {
public:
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

    void renderOled();

private:
    void initOled();
    void initServos();
    void initSdCard();
    void initAudioI2s();
    void initTimer60Hz();
    bool initMPU6050();
    void initTouchSensors();
    void updateI2sClock(uint32_t sampleRate, uint8_t channels);
    uint32_t angleToDuty(int angle) const;
    static void onTimer60Hz(void *arg);

    bool m_rotate180;

    esp_lcd_panel_handle_t m_panelHandle = nullptr;
    uint8_t m_ssd1306Buffer[128 * 64 / 8]{};
    esp_timer_handle_t m_timer60Hz = nullptr;
    
    // I2C configuration for IMU
    i2c_master_dev_handle_t m_mpuHandle = nullptr;
    // Add to private members in ApplicationESP.h:
    static void oledRenderTask(void *arg);
    TaskHandle_t m_oledTaskHandle = nullptr;
    float m_cachedImu[3] = {0.0f, 0.0f, 1.0f};

    // ESP32 Audio & SD Card state
    i2s_chan_handle_t m_i2sTxHandle = nullptr;
    esp_audio_simple_dec_handle_t m_decHandle = nullptr;
    FILE* m_audioFile = nullptr;
    uint8_t* m_audioInBuf = nullptr;
    uint8_t* m_audioOutBuf = nullptr;
    size_t m_audioInBufSize = 2048;
    size_t m_audioOutBufSize = 4096;
    size_t m_audioInBytesLeft = 0;
    size_t m_audioInOffset = 0;
    bool m_i2sConfigured = false;
    bool m_audioEof = false;

    static constexpr const char *TAG = "ApplicationESP";
};

#endif // APPLICATIONESP_H
