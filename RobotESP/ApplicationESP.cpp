#include "ApplicationESP.h"
#include "driver/sdmmc_host.h"
#include "esp_audio_dec_default.h"
#include "esp_audio_simple_dec_default.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ssd1306.h"
#include "esp_log.h"
#include "esp_vfs_fat.h"
#include "sdmmc_cmd.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dirent.h>

#ifndef max
#define max(a, b) (((a) > (b)) ? (a) : (b))
#endif

#ifndef min
#define min(a, b) (((a) < (b)) ? (a) : (b))
#endif

constexpr uint32_t I2C_OLED_CLK_HZ = 800000;
constexpr uint32_t I2C_MPU_CLK_HZ = 400000;

// Task Rates
constexpr TickType_t CONTROL_PERIOD_TICKS = pdMS_TO_TICKS(16); // ~60 Hz
constexpr TickType_t IMU_PERIOD_TICKS = pdMS_TO_TICKS(10);     // 100 Hz
constexpr TickType_t OLED_PERIOD_TICKS = pdMS_TO_TICKS(33);    // ~30 FPS

// Servo LEDC PWM Settings (50 Hz, 14-bit resolution)
constexpr ledc_mode_t SERVO_LEDC_MODE = LEDC_LOW_SPEED_MODE;
constexpr ledc_timer_t SERVO_LEDC_TIMER = LEDC_TIMER_0;
constexpr ledc_timer_bit_t SERVO_DUTY_RES = LEDC_TIMER_14_BIT;
constexpr uint32_t SERVO_FREQ_HZ = 50;
constexpr uint32_t SERVO_MAX_DUTY = (1 << 14) - 1; // 16383
constexpr uint32_t SERVO_PERIOD_US = 20000;        // 20 ms
constexpr int SERVO_MIN_PULSE_US = 500;
constexpr int SERVO_CENTER_PULSE_US = 1500;
constexpr int SERVO_MAX_PULSE_US = 2500;

// --- Onboard microSD Pins (ESP32-S3-N16R8 1-bit SDMMC) ---
constexpr gpio_num_t SD_CMD_PIN = GPIO_NUM_38;
constexpr gpio_num_t SD_CLK_PIN = GPIO_NUM_39;
constexpr gpio_num_t SD_D0_PIN = GPIO_NUM_40;
constexpr const char *MOUNT_POINT = "/sdcard";

// --- MAX98357A I2S Pins ---
constexpr gpio_num_t I2S_LRC_PIN = GPIO_NUM_14;
constexpr gpio_num_t I2S_DOUT_PIN = GPIO_NUM_17;
constexpr gpio_num_t I2S_BCLK_PIN = GPIO_NUM_18;

// OLED SSD1306 (I2C Port 0)
constexpr i2c_port_num_t OLED_I2C_SRC = I2C_NUM_0;
constexpr gpio_num_t OLED_SCL_PIN = GPIO_NUM_6;
constexpr gpio_num_t OLED_SDA_PIN = GPIO_NUM_7;
constexpr uint8_t OLED_ADDR = 0x3C;

// MPU6050 IMU (I2C Port 1)
constexpr i2c_port_num_t MPU_I2C_SRC = I2C_NUM_1;
constexpr gpio_num_t MPU_SCL_PIN = GPIO_NUM_15;
constexpr gpio_num_t MPU_SDA_PIN = GPIO_NUM_16;
constexpr uint8_t MPU6050_ADDR = 0x68;

// Touch Sensors & Button
constexpr gpio_num_t TOUCH_PINS[] = {
    GPIO_NUM_5, // TOUCH_HEAD_PIN
    GPIO_NUM_1, // TOUCH_BELLY_PIN
    GPIO_NUM_2, // TOUCH_BACK_PIN
    GPIO_NUM_42 // BUTTON_PIN
};

// Servo GPIOs (Moved MOTOR_ARM_RIGHT from GPIO 39 to GPIO 48 to avoid SD_CLK conflict)
constexpr gpio_num_t SERVO_PINS[MAX_MOTOR] = {
    GPIO_NUM_4,  // MOTOR_HEAD
    GPIO_NUM_41, // MOTOR_ARM_LEFT
    GPIO_NUM_48, // MOTOR_ARM_RIGHT
    GPIO_NUM_47  // MOTOR_BODY
};

ApplicationESP::ApplicationESP()
    : m_rotate180(true)
{
    std::memset(m_ssd1306Buffer, 0x00, sizeof(m_ssd1306Buffer));
    std::memset(m_lastServoAngles, 0, sizeof(m_lastServoAngles));
    m_audioMutex = xSemaphoreCreateMutex();
    m_errorMutex = xSemaphoreCreateMutex();
}

ApplicationESP::~ApplicationESP()
{
    m_tasksRunning.store(false);
    vTaskDelay(pdMS_TO_TICKS(50));

    if (m_controlTaskHandle)
        vTaskDelete(m_controlTaskHandle);
    if (m_imuTaskHandle)
        vTaskDelete(m_imuTaskHandle);
    if (m_oledTaskHandle)
        vTaskDelete(m_oledTaskHandle);
    if (m_audioTaskHandle)
        vTaskDelete(m_audioTaskHandle);

    stopAudioFile();

    if (m_i2sTxHandle)
    {
        i2s_channel_disable(m_i2sTxHandle);
        i2s_del_channel(m_i2sTxHandle);
    }
    if (m_audioMutex)
    {
        vSemaphoreDelete(m_audioMutex);
    }
    if (m_errorMutex)
    {
        vSemaphoreDelete(m_errorMutex);
    }
    std::free(m_audioInBuf);
    std::free(m_audioOutBuf);
    esp_audio_simple_dec_unregister_default();
    esp_audio_dec_unregister_default();
}

// ============================================================================
// Thread-Safe Error Log Helpers (Non-fatal error recording)
// ============================================================================
void ApplicationESP::recordError(const char *fmt, ...)
{
    char msg[256];
    va_list args;
    va_start(args, fmt);
    vsnprintf(msg, sizeof(msg), fmt, args);
    va_end(args);

    ESP_LOGE(TAG, "%s", msg);

    char entry[300];
    snprintf(entry, sizeof(entry), "[%ld ms] %s", getSystemTime(), msg);

    if (m_errorMutex && xSemaphoreTake(m_errorMutex, pdMS_TO_TICKS(20)) == pdTRUE)
    {
        if (m_errorLog.size() >= MAX_ERROR_LOG_ENTRIES)
        {
            m_errorLog.erase(m_errorLog.begin());
        }
        m_errorLog.emplace_back(entry);
        xSemaphoreGive(m_errorMutex);
    }
}

ApplicationESP::StringList ApplicationESP::getErrorLogs() const
{
    StringList copy;
    if (m_errorMutex && xSemaphoreTake(m_errorMutex, pdMS_TO_TICKS(20)) == pdTRUE)
    {
        copy = m_errorLog;
        xSemaphoreGive(m_errorMutex);
    }
    return copy;
}

std::string ApplicationESP::getLastError() const
{
    std::string last;
    if (m_errorMutex && xSemaphoreTake(m_errorMutex, pdMS_TO_TICKS(20)) == pdTRUE)
    {
        if (!m_errorLog.empty())
        {
            last = m_errorLog.back();
        }
        xSemaphoreGive(m_errorMutex);
    }
    return last;
}

bool ApplicationESP::hasErrors() const
{
    bool any = false;
    if (m_errorMutex && xSemaphoreTake(m_errorMutex, pdMS_TO_TICKS(20)) == pdTRUE)
    {
        any = !m_errorLog.empty();
        xSemaphoreGive(m_errorMutex);
    }
    return any;
}

void ApplicationESP::clearErrorLogs()
{
    if (m_errorMutex && xSemaphoreTake(m_errorMutex, pdMS_TO_TICKS(20)) == pdTRUE)
    {
        m_errorLog.clear();
        xSemaphoreGive(m_errorMutex);
    }
}

// ============================================================================
// System Initialization (Continues running even if individual devices fail)
// ============================================================================
void ApplicationESP::initRobot()
{
    initOled();
    initServos();
    initSdCard();
    initAudioI2s();
    initMPU6050();
    initTouchSensors();

    m_tasksRunning.store(true);
    m_logicTimerEnabled.store(true);

    // Core 1: Real-Time Control, IMU & OLED
    if (xTaskCreatePinnedToCore(&ApplicationESP::controlTask60Hz, "ctrl_60hz", 4096, this, 6, &m_controlTaskHandle, 1) != pdPASS)
    {
        recordError("Failed to create controlTask60Hz");
    }
    if (xTaskCreatePinnedToCore(&ApplicationESP::imuPollTask, "imu_task", 3072, this, 5, &m_imuTaskHandle, 1) != pdPASS)
    {
        recordError("Failed to create imuPollTask");
    }
    if (xTaskCreatePinnedToCore(&ApplicationESP::oledRenderTask, "oled_task", 4096, this, 2, &m_oledTaskHandle, 1) != pdPASS)
    {
        recordError("Failed to create oledRenderTask");
    }

    // Core 0: Heavy SD Card File I/O & MP3 Decoding -> I2S DMA
    if (xTaskCreatePinnedToCore(&ApplicationESP::audioDecodeTask, "audio_tsk", 24576, this, 5, &m_audioTaskHandle, 0) != pdPASS)
    {
        recordError("Failed to create audioDecodeTask");
    }

    this->printf("Robot initialized (errors recorded: %zu)", getErrorLogs().size());
}

void ApplicationESP::controlTask60Hz(void *arg)
{
    auto *self = (ApplicationESP *)arg;
    TickType_t lastWakeTime = xTaskGetTickCount();

    while (self->m_tasksRunning.load())
    {
        if (self->m_logicTimerEnabled.load())
        {
            self->executeTimeLoop();
            self->executeMotionLoop();
            self->executeOledLoop();
            self->executeInputLoop();
        }
        vTaskDelayUntil(&lastWakeTime, CONTROL_PERIOD_TICKS);
    }
    vTaskDelete(nullptr);
}

void ApplicationESP::imuPollTask(void *arg)
{
    auto *self = (ApplicationESP *)arg;
    TickType_t lastWakeTime = xTaskGetTickCount();
    uint8_t reg = 0x3B;
    uint8_t data[6] = {0};

    while (self->m_tasksRunning.load())
    {
        if (self->m_mpuHandle)
        {
            if (i2c_master_transmit_receive(self->m_mpuHandle, &reg, 1, data, sizeof(data), pdMS_TO_TICKS(10)) == ESP_OK)
            {
                int16_t rx = (data[0] << 8) | data[1];
                int16_t ry = (data[2] << 8) | data[3];
                int16_t rz = (data[4] << 8) | data[5];

                float ax = rx / 16384.0f;
                float ay = ry / 16384.0f;
                float az = rz / 16384.0f;

                taskENTER_CRITICAL(&self->m_imuSpinlock);
                self->m_cachedImu[0] = ax;
                self->m_cachedImu[1] = ay;
                self->m_cachedImu[2] = az;
                taskEXIT_CRITICAL(&self->m_imuSpinlock);
            }
        }
        vTaskDelayUntil(&lastWakeTime, IMU_PERIOD_TICKS);
    }
    vTaskDelete(nullptr);
}

void ApplicationESP::oledRenderTask(void *arg)
{
    auto *self = (ApplicationESP *)arg;
    TickType_t lastWakeTime = xTaskGetTickCount();

    while (self->m_tasksRunning.load())
    {
        self->renderOled();
        vTaskDelayUntil(&lastWakeTime, OLED_PERIOD_TICKS);
    }
    vTaskDelete(nullptr);
}

void ApplicationESP::audioDecodeTask(void *arg)
{
    auto *self = (ApplicationESP *)arg;

    while (self->m_tasksRunning.load())
    {
        int status = -1;

        if (xSemaphoreTake(self->m_audioMutex, pdMS_TO_TICKS(10)) == pdTRUE)
        {
            if (self->m_audioFile && self->m_decHandle)
            {
                status = self->stepAudioDecode();
                if (status <= 0)
                {
                    self->stopAudioFile();
                }
            }
            xSemaphoreGive(self->m_audioMutex);
        }

        if (status == 1)
        {
            taskYIELD();
        }
        else
        {
            vTaskDelay(pdMS_TO_TICKS(15));
        }
    }
    vTaskDelete(nullptr);
}

// ============================================================================
// Non-Fatal Hardware Initializers
// ============================================================================
bool ApplicationESP::initOled()
{
    i2c_master_bus_handle_t i2c_bus = nullptr;
    i2c_master_bus_config_t bus_config = {};
    bus_config.clk_source = I2C_CLK_SRC_DEFAULT;
    bus_config.glitch_ignore_cnt = 7;
    bus_config.i2c_port = OLED_I2C_SRC;
    bus_config.sda_io_num = OLED_SDA_PIN;
    bus_config.scl_io_num = OLED_SCL_PIN;
    bus_config.flags.enable_internal_pullup = true;
    esp_err_t err = i2c_new_master_bus(&bus_config, &i2c_bus);
    if (err != ESP_OK)
    {
        recordError("OLED I2C bus init failed: %s", esp_err_to_name(err));
        return false;
    }
    esp_lcd_panel_io_handle_t io_handle = nullptr;
    esp_lcd_panel_io_i2c_config_t io_config = {};
    io_config.dev_addr = OLED_ADDR;
    io_config.scl_speed_hz = I2C_OLED_CLK_HZ;
    io_config.control_phase_bytes = 1;
    io_config.lcd_cmd_bits = 8;
    io_config.lcd_param_bits = 8;
    io_config.dc_bit_offset = 6;
    err = esp_lcd_new_panel_io_i2c(i2c_bus, &io_config, &io_handle);
    if (err != ESP_OK)
    {
        recordError("OLED panel IO init failed: %s", esp_err_to_name(err));
        return false;
    }
    esp_lcd_panel_ssd1306_config_t ssd1306_config = {};
    ssd1306_config.height = (uint8_t)getScreenHeight();
    esp_lcd_panel_dev_config_t panel_config = {};
    panel_config.bits_per_pixel = 1;
    panel_config.reset_gpio_num = GPIO_NUM_NC;
    panel_config.vendor_config = &ssd1306_config;
    err = esp_lcd_new_panel_ssd1306(io_handle, &panel_config, &m_panelHandle);
    if (err != ESP_OK)
    {
        recordError("OLED SSD1306 driver init failed: %s", esp_err_to_name(err));
        m_panelHandle = nullptr;
        return false;
    }
    if ((err = esp_lcd_panel_reset(m_panelHandle)) != ESP_OK ||
        (err = esp_lcd_panel_init(m_panelHandle)) != ESP_OK)
    {
        recordError("OLED reset/init failed: %s", esp_err_to_name(err));
        m_panelHandle = nullptr;
        return false;
    }
    if (m_rotate180)
    {
        esp_lcd_panel_mirror(m_panelHandle, true, true);
    }
    err = esp_lcd_panel_disp_on_off(m_panelHandle, true);
    if (err != ESP_OK)
    {
        recordError("OLED display on failed: %s", esp_err_to_name(err));
        return false;
    }
    return true;
}
bool ApplicationESP::initServos()
{
    ledc_timer_config_t timer_conf = {};
    timer_conf.speed_mode = SERVO_LEDC_MODE;
    timer_conf.duty_resolution = SERVO_DUTY_RES;
    timer_conf.timer_num = SERVO_LEDC_TIMER;
    timer_conf.freq_hz = SERVO_FREQ_HZ;
    timer_conf.clk_cfg = LEDC_AUTO_CLK;
    esp_err_t err = ledc_timer_config(&timer_conf);
    if (err != ESP_OK)
    {
        recordError("Servo LEDC timer config failed: %s", esp_err_to_name(err));
        m_servosReady = false;
        return false;
    }
    uint32_t centerDuty = angleToDuty(0);
    for (int i = 0; i < (int)MAX_MOTOR; i++)
    {
        m_lastServoAngles[i] = 0;
        ledc_channel_config_t ch_conf = {};
        ch_conf.gpio_num = SERVO_PINS[i];
        ch_conf.speed_mode = SERVO_LEDC_MODE;
        ch_conf.channel = (ledc_channel_t)i;
        ch_conf.intr_type = LEDC_INTR_DISABLE;
        ch_conf.timer_sel = SERVO_LEDC_TIMER;
        ch_conf.duty = centerDuty;
        ch_conf.hpoint = 0;
        err = ledc_channel_config(&ch_conf);
        if (err != ESP_OK)
        {
            recordError("Servo channel %d (GPIO %d) config failed: %s", i, SERVO_PINS[i], esp_err_to_name(err));
            m_servosReady = false;
            return false;
        }
    }
    m_servosReady = true;
    return true;
}
uint32_t ApplicationESP::angleToDuty(int angle) const
{
    int pulseUs = SERVO_CENTER_PULSE_US + (angle * 1000) / 90;
    pulseUs = max(SERVO_MIN_PULSE_US, min(pulseUs, SERVO_MAX_PULSE_US));
    return ((uint32_t)pulseUs * SERVO_MAX_DUTY) / SERVO_PERIOD_US;
}
void ApplicationESP::enableMotor(MOTOR motorID, bool enable)
{
    if (!m_servosReady)
        return;
    int idx = (int)motorID;
    if (idx < 0 || idx >= (int)MAX_MOTOR)
        return;
    ledc_channel_t channel = (ledc_channel_t)idx;
    taskENTER_CRITICAL(&m_servoSpinlock);
    uint32_t duty = enable ? angleToDuty(m_lastServoAngles[idx]) : 0;
    ledc_set_duty(SERVO_LEDC_MODE, channel, duty);
    ledc_update_duty(SERVO_LEDC_MODE, channel);
    taskEXIT_CRITICAL(&m_servoSpinlock);
}
void ApplicationESP::setMotorAngle(MOTOR motorID, int angle)
{
    if (!m_servosReady)
        return;
    int idx = (int)motorID;
    if (idx < 0 || idx >= (int)MAX_MOTOR)
        return;
    ledc_channel_t channel = (ledc_channel_t)idx;
    uint32_t duty = angleToDuty(angle);
    taskENTER_CRITICAL(&m_servoSpinlock);
    m_lastServoAngles[idx] = angle;
    ledc_set_duty(SERVO_LEDC_MODE, channel, duty);
    ledc_update_duty(SERVO_LEDC_MODE, channel);
    taskEXIT_CRITICAL(&m_servoSpinlock);
}
bool ApplicationESP::isButtonPressed(TOUCH touchID)
{
    int idx = (int)touchID;
    if (idx < 0 || idx >= (int)MAX_TOUCH)
        return false;
    return gpio_get_level(TOUCH_PINS[idx]) == 1;
}
bool ApplicationESP::getImuParam(IMU imuID, float *paramArray)
{
    if (IMU_HEAD == imuID && paramArray)
    {
        taskENTER_CRITICAL(&m_imuSpinlock);
        paramArray[0] = m_cachedImu[0];
        paramArray[1] = m_cachedImu[1];
        paramArray[2] = m_cachedImu[2];
        taskEXIT_CRITICAL(&m_imuSpinlock);
        return true;
    }
    return false;
}
bool ApplicationESP::initMPU6050()
{
    i2c_master_bus_config_t bus_cfg = {};
    bus_cfg.clk_source = I2C_CLK_SRC_DEFAULT;
    bus_cfg.i2c_port = MPU_I2C_SRC;
    bus_cfg.scl_io_num = MPU_SCL_PIN;
    bus_cfg.sda_io_num = MPU_SDA_PIN;
    bus_cfg.glitch_ignore_cnt = 7;
    bus_cfg.flags.enable_internal_pullup = true;
    i2c_master_bus_handle_t mpu_bus = nullptr;
    esp_err_t err = i2c_new_master_bus(&bus_cfg, &mpu_bus);
    if (err != ESP_OK)
    {
        recordError("MPU6050 I2C bus init failed: %s", esp_err_to_name(err));
        return false;
    }
    i2c_device_config_t dev_cfg = {};
    dev_cfg.dev_addr_length = I2C_ADDR_BIT_LEN_7;
    dev_cfg.device_address = MPU6050_ADDR;
    dev_cfg.scl_speed_hz = I2C_MPU_CLK_HZ;
    err = i2c_master_bus_add_device(mpu_bus, &dev_cfg, &m_mpuHandle);
    if (err != ESP_OK)
    {
        recordError("MPU6050 add device failed: %s", esp_err_to_name(err));
        m_mpuHandle = nullptr;
        return false;
    }
    uint8_t wake_cmd[2] = {0x6B, 0x00};
    err = i2c_master_transmit(m_mpuHandle, wake_cmd, 2, 100);
    if (err != ESP_OK)
    {
        recordError("MPU6050 wake command failed: %s", esp_err_to_name(err));
        m_mpuHandle = nullptr;
        return false;
    }
    return true;
}
void ApplicationESP::initTouchSensors()
{
    for (int i = 0; i < MAX_TOUCH; i++)
    {
        gpio_reset_pin(TOUCH_PINS[i]);
        gpio_set_direction(TOUCH_PINS[i], GPIO_MODE_INPUT);
        gpio_set_pull_mode(TOUCH_PINS[i], GPIO_PULLDOWN_ONLY);
    }
}
void ApplicationESP::renderOled()
{
    if (!m_panelHandle)
        return;
    const unsigned char *src = getScreenData();
    const int width = getScreenWidth();
    const int height = getScreenHeight();
    if (!src)
        return;
    std::memset(m_ssd1306Buffer, 0x00, sizeof(m_ssd1306Buffer));
    const int srcBytesPerRow = width / 8;
    for (int page = 0; page < (height / 8); page++)
    {
        int baseY = page * 8;
        int dstRowOffset = page * width;
        for (int bit = 0; bit < 8; bit++)
        {
            int y = baseY + bit;
            uint8_t dstMask = 1 << bit;
            const unsigned char *srcRow = src + (y * srcBytesPerRow);
            for (int byteCol = 0; byteCol < srcBytesPerRow; byteCol++)
            {
                uint8_t srcByte = srcRow[byteCol];
                if (srcByte == 0)
                    continue;
                int baseX = byteCol * 8;
                if (srcByte & 0x80)
                    m_ssd1306Buffer[dstRowOffset + baseX + 0] |= dstMask;
                if (srcByte & 0x40)
                    m_ssd1306Buffer[dstRowOffset + baseX + 1] |= dstMask;
                if (srcByte & 0x20)
                    m_ssd1306Buffer[dstRowOffset + baseX + 2] |= dstMask;
                if (srcByte & 0x10)
                    m_ssd1306Buffer[dstRowOffset + baseX + 3] |= dstMask;
                if (srcByte & 0x08)
                    m_ssd1306Buffer[dstRowOffset + baseX + 4] |= dstMask;
                if (srcByte & 0x04)
                    m_ssd1306Buffer[dstRowOffset + baseX + 5] |= dstMask;
                if (srcByte & 0x02)
                    m_ssd1306Buffer[dstRowOffset + baseX + 6] |= dstMask;
                if (srcByte & 0x01)
                    m_ssd1306Buffer[dstRowOffset + baseX + 7] |= dstMask;
            }
        }
    }
    esp_lcd_panel_draw_bitmap(m_panelHandle, 0, 0, width, height, m_ssd1306Buffer);
}
int ApplicationESP::printf(const char *fmt, ...)
{
    char buf[256];
    va_list args;
    va_start(args, fmt);
    int len = vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    if (len > 0)
    {
        ESP_LOGI(TAG, "%s", buf);
    }
    return len;
}
void ApplicationESP::msleep(int millis)
{
    if (millis > 0)
    {
        vTaskDelay(pdMS_TO_TICKS(millis));
    }
}
long ApplicationESP::getSystemTime()
{
    return (long)(esp_timer_get_time() / 1000ULL);
}
void ApplicationESP::enableHardwareTimer(bool enable)
{
    m_logicTimerEnabled.store(enable);
}
bool ApplicationESP::initSdCard()
{
    esp_vfs_fat_sdmmc_mount_config_t mount_config = {};
    mount_config.format_if_mount_failed = false;
    mount_config.max_files = 5;
    mount_config.allocation_unit_size = 16 * 1024;
    sdmmc_host_t host = SDMMC_HOST_DEFAULT();
    host.flags = SDMMC_HOST_FLAG_1BIT;
    sdmmc_slot_config_t slot_config = SDMMC_SLOT_CONFIG_DEFAULT();
    slot_config.width = 1;
    slot_config.cmd = SD_CMD_PIN;
    slot_config.clk = SD_CLK_PIN;
    slot_config.d0 = SD_D0_PIN;
    slot_config.flags |= SDMMC_SLOT_FLAG_INTERNAL_PULLUP;
    sdmmc_card_t *card = nullptr;
    esp_err_t ret = esp_vfs_fat_sdmmc_mount(MOUNT_POINT, &host, &slot_config, &mount_config, &card);
    if (ret != ESP_OK)
    {
        recordError("Failed to mount SD card in 1-bit SDMMC mode (%s)", esp_err_to_name(ret));
        m_sdCardMounted = false;
        return false;
    }
    m_sdCardMounted = true;
    ESP_LOGI(TAG, "SD card mounted at %s", MOUNT_POINT);
    sdmmc_card_print_info(stdout, card);
    return true;
}
bool ApplicationESP::initAudioI2s()
{
    esp_audio_dec_register_default();
    esp_audio_simple_dec_register_default();
    m_audioInBuf = (uint8_t *)std::malloc(m_audioInBufSize);
    m_audioOutBuf = (uint8_t *)std::malloc(m_audioOutBufSize);
    if (!m_audioInBuf || !m_audioOutBuf)
    {
        recordError("Failed to allocate audio buffers");
        return false;
    }
    i2s_chan_config_t chan_cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
    chan_cfg.auto_clear = true;
    chan_cfg.dma_desc_num = 8;
    chan_cfg.dma_frame_num = 512;
    esp_err_t err = i2s_new_channel(&chan_cfg, &m_i2sTxHandle, nullptr);
    if (err != ESP_OK)
    {
        recordError("I2S new channel failed: %s", esp_err_to_name(err));
        m_i2sTxHandle = nullptr;
        return false;
    }
    i2s_std_config_t std_cfg = {
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(44100),
        .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO),
        .gpio_cfg = {
            .mclk = I2S_GPIO_UNUSED,
            .bclk = I2S_BCLK_PIN,
            .ws = I2S_LRC_PIN,
            .dout = I2S_DOUT_PIN,
            .din = I2S_GPIO_UNUSED,
            .invert_flags = {.mclk_inv = false, .bclk_inv = false, .ws_inv = false},
        },
    };
    if ((err = i2s_channel_init_std_mode(m_i2sTxHandle, &std_cfg)) != ESP_OK ||
        (err = i2s_channel_enable(m_i2sTxHandle)) != ESP_OK)
    {
        recordError("I2S std init/enable failed: %s", esp_err_to_name(err));
        i2s_del_channel(m_i2sTxHandle);
        m_i2sTxHandle = nullptr;
        return false;
    }
    return true;
}
void ApplicationESP::updateI2sClock(uint32_t sampleRate, uint8_t channels)
{
    if (!m_i2sTxHandle)
        return;
    ESP_LOGI(TAG, "Configuring I2S: sampleRate=%lu Hz, channels=%d", (unsigned long)sampleRate, channels);
    i2s_channel_disable(m_i2sTxHandle);
    i2s_std_clk_config_t clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(sampleRate);
    i2s_std_slot_config_t slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(
        I2S_DATA_BIT_WIDTH_16BIT,
        (channels == 1) ? I2S_SLOT_MODE_MONO : I2S_SLOT_MODE_STEREO);
    if (channels == 1)
    {
        slot_cfg.slot_mask = I2S_STD_SLOT_BOTH;
    }
    esp_err_t err = i2s_channel_reconfig_std_clock(m_i2sTxHandle, &clk_cfg);
    if (err != ESP_OK)
    {
        recordError("I2S reconfig clock failed (%lu Hz): %s", (unsigned long)sampleRate, esp_err_to_name(err));
    }
    err = i2s_channel_reconfig_std_slot(m_i2sTxHandle, &slot_cfg);
    if (err != ESP_OK)
    {
        recordError("I2S reconfig slot failed (ch=%d): %s", channels, esp_err_to_name(err));
    }
    err = i2s_channel_enable(m_i2sTxHandle);
    if (err != ESP_OK)
    {
        recordError("I2S re-enable failed: %s", esp_err_to_name(err));
    }
}
bool ApplicationESP::startAudioFile(const char *filePath)
{
    if (!m_audioMutex || !m_i2sTxHandle || !m_audioInBuf || !m_audioOutBuf)
    {
        recordError("Audio subsystem not ready to play %s", filePath ? filePath : "(null)");
        return false;
    }
    xSemaphoreTake(m_audioMutex, portMAX_DELAY);
    if (m_audioFile)
    {
        std::fclose(m_audioFile);
        m_audioFile = nullptr;
    }
    if (m_decHandle)
    {
        esp_audio_simple_dec_close(m_decHandle);
        m_decHandle = nullptr;
    }
    m_isPlaying.store(false);
    m_audioFile = std::fopen(filePath, "rb");
    if (!m_audioFile)
    {
        recordError("Failed to open audio file: %s", filePath);
        xSemaphoreGive(m_audioMutex);
        return false;
    }
    esp_audio_simple_dec_cfg_t cfg = {};
    cfg.dec_type = ESP_AUDIO_SIMPLE_DEC_TYPE_MP3;
    cfg.use_frame_dec = false;
    esp_audio_err_t decErr = esp_audio_simple_dec_open(&cfg, &m_decHandle);
    if (decErr != ESP_AUDIO_ERR_OK)
    {
        recordError("Failed to open MP3 decoder for %s (err=%d)", filePath, decErr);
        std::fclose(m_audioFile);
        m_audioFile = nullptr;
        xSemaphoreGive(m_audioMutex);
        return false;
    }
    m_audioInBytesLeft = 0;
    m_audioInOffset = 0;
    m_consecutiveDecodeErrors = 0;
    m_i2sConfigured = false;
    m_audioEof = false;
    m_isPlaying.store(true);
    ESP_LOGI(TAG, "Started playing: %s", filePath);
    xSemaphoreGive(m_audioMutex);
    return true;
}
int ApplicationESP::stepAudioDecode()
{
    if (!m_audioFile || !m_decHandle || !m_i2sTxHandle)
    {
        return -1;
    }
    // 1. Refill compressed MP3 buffer from SD card when below 50%
    if (!m_audioEof && m_audioInBytesLeft < (m_audioInBufSize / 2))
    {
        if (m_audioInBytesLeft > 0 && m_audioInOffset > 0)
        {
            std::memmove(m_audioInBuf, m_audioInBuf + m_audioInOffset, m_audioInBytesLeft);
        }
        m_audioInOffset = 0;
        size_t spaceLeft = m_audioInBufSize - m_audioInBytesLeft;
        size_t bytesRead = std::fread(m_audioInBuf + m_audioInBytesLeft, 1, spaceLeft, m_audioFile);
        if (bytesRead == 0)
        {
            if (std::ferror(m_audioFile))
            {
                recordError("SD card read error during playback");
            }
            m_audioEof = true;
        }
        else
        {
            m_audioInBytesLeft += bytesRead;
        }
    }
    // 2. Decode one MP3 frame
    esp_audio_simple_dec_raw_t raw = {};
    raw.buffer = m_audioInBuf + m_audioInOffset;
    raw.len = (uint32_t)m_audioInBytesLeft;
    raw.eos = m_audioEof;
    esp_audio_simple_dec_out_t outFrame = {};
    outFrame.buffer = m_audioOutBuf;
    outFrame.len = (uint32_t)m_audioOutBufSize;
    esp_audio_err_t ret = esp_audio_simple_dec_process(m_decHandle, &raw, &outFrame);
    if (ret == ESP_AUDIO_ERR_BUFF_NOT_ENOUGH)
    {
        uint8_t *newBuf = (uint8_t *)std::realloc(m_audioOutBuf, outFrame.needed_size);
        if (!newBuf)
        {
            recordError("Out of memory resizing PCM buffer to %lu bytes", (unsigned long)outFrame.needed_size);
            return -1;
        }
        m_audioOutBuf = newBuf;
        m_audioOutBufSize = outFrame.needed_size;
        return 1;
    }
    // Advance input buffer by consumed bytes
    m_audioInOffset += raw.consumed;
    m_audioInBytesLeft -= raw.consumed;
    if (ret == ESP_AUDIO_ERR_DATA_LACK)
    {
        if (m_audioEof && raw.consumed == 0)
        {
            return 0; // True end of stream
        }
        return 1; // Loop around to fread() more data
    }
    if (ret != ESP_AUDIO_ERR_OK)
    {
        m_consecutiveDecodeErrors++;
        recordError("MP3 decode error: %d (attempt %d/%d, bytesLeft=%zu)",
                    ret, m_consecutiveDecodeErrors, MAX_CONSECUTIVE_DECODE_ERRORS, m_audioInBytesLeft);
        // If decoder didn't advance, skip 1 byte to resync to next MP3 frame header
        if (raw.consumed == 0 && m_audioInBytesLeft > 0)
        {
            m_audioInOffset += 1;
            m_audioInBytesLeft -= 1;
        }
        if (m_consecutiveDecodeErrors >= MAX_CONSECUTIVE_DECODE_ERRORS ||
            (m_audioEof && m_audioInBytesLeft == 0))
        {
            recordError("Aborting corrupted MP3 stream after %d consecutive errors", m_consecutiveDecodeErrors);
            return -1;
        }
        return 1; // Keep running and try next frame
    }
    m_consecutiveDecodeErrors = 0;
    // 3. Configure I2S clock on first decoded frame
    if (!m_i2sConfigured && outFrame.decoded_size > 0)
    {
        esp_audio_simple_dec_info_t info = {};
        if (esp_audio_simple_dec_get_info(m_decHandle, &info) == ESP_AUDIO_ERR_OK && info.sample_rate > 0)
        {
            updateI2sClock(info.sample_rate, info.channel);
            m_i2sConfigured = true;
        }
    }
    // 4. Stream PCM samples to MAX98357A via I2S DMA
    if (outFrame.decoded_size > 0)
    {
        size_t written = 0;
        esp_err_t i2sErr = i2s_channel_write(m_i2sTxHandle, outFrame.buffer, outFrame.decoded_size,
                                             &written, pdMS_TO_TICKS(500));
        if (i2sErr != ESP_OK)
        {
            recordError("I2S write timeout/error: %s", esp_err_to_name(i2sErr));
        }
    }
    // 5. Return 0 when end-of-stream is reached
    if (m_audioEof && outFrame.decoded_size == 0 && m_audioInBytesLeft == 0)
    {
        return 0;
    }
    return 1;
}
void ApplicationESP::stopAudioFile()
{
    bool tookMutex = false;
    if (m_audioMutex && xSemaphoreGetMutexHolder(m_audioMutex) != xTaskGetCurrentTaskHandle())
    {
        xSemaphoreTake(m_audioMutex, portMAX_DELAY);
        tookMutex = true;
    }
    if (m_audioFile)
    {
        std::fclose(m_audioFile);
        m_audioFile = nullptr;
    }
    if (m_decHandle)
    {
        esp_audio_simple_dec_close(m_decHandle);
        m_decHandle = nullptr;
    }
    m_isPlaying.store(false);
    if (tookMutex)
    {
        xSemaphoreGive(m_audioMutex);
    }
}
ApplicationESP::StringList ApplicationESP::getAudioFiles(const char *dirPath)
{
    StringList playlist;
    if (!m_sdCardMounted)
    {
        recordError("Cannot list audio files: SD card not mounted");
        return playlist;
    }
    DIR *dir = opendir(dirPath);
    if (!dir)
    {
        recordError("Failed to open directory: %s", dirPath);
        return playlist;
    }
    struct dirent *entry;
    while ((entry = readdir(dir)) != nullptr)
    {
        if (entry->d_type != DT_REG)
            continue;
        std::string name = entry->d_name;
        if (name.size() > 4)
        {
            std::string ext = name.substr(name.size() - 4);
            for (auto &c : ext)
                c = (char)std::tolower((unsigned char)c);
            if (ext == ".mp3")
            {
                playlist.push_back(std::string(dirPath) + "/" + name);
            }
        }
    }
    closedir(dir);
    std::sort(playlist.begin(), playlist.end());
    return playlist;
}
void ApplicationESP::playAllAudioFiles(const char *dirPath, int delayBetweenMs)
{
    StringList playlist = getAudioFiles(dirPath);
    ESP_LOGI(TAG, "Found %zu MP3 files in %s", playlist.size(), dirPath);
    for (const auto &filepath : playlist)
    {
        if (!startAudioFile(filepath.c_str()))
        {
            continue;
        }
        while (isAudioPlaying())
        {
            msleep(20);
        }
        if (delayBetweenMs > 0)
        {
            msleep(delayBetweenMs);
        }
    }
    ESP_LOGI(TAG, "Finished playing playlist.");
}