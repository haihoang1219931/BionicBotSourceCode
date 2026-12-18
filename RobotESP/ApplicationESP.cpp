#include "ApplicationESP.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_audio_dec_default.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ssd1306.h"
#include "esp_vfs_fat.h"
#include "sdmmc_cmd.h"
#include "driver/sdspi_host.h"
#include "driver/spi_common.h"
#include "esp_log.h"
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <math.h>

#ifndef max
#define max(a, b) (((a) > (b)) ? (a) : (b))
#endif

#ifndef min
#define min(a, b) (((a) < (b)) ? (a) : (b))
#endif
static const char *TAG = "ApplicationESP";
constexpr uint32_t I2C_CLK_HZ = 800000;
constexpr uint64_t TIMER_60HZ_US = 16667; // 60 Hz = 16.667 ms

// Servo LEDC PWM Settings (50 Hz, 14-bit resolution)
constexpr ledc_mode_t SERVO_LEDC_MODE        = LEDC_LOW_SPEED_MODE;
constexpr ledc_timer_t SERVO_LEDC_TIMER      = LEDC_TIMER_0;
constexpr ledc_timer_bit_t SERVO_DUTY_RES    = LEDC_TIMER_14_BIT;
constexpr uint32_t SERVO_FREQ_HZ             = 50;
constexpr uint32_t SERVO_MAX_DUTY            = (1 << 14) - 1; // 16383
constexpr uint32_t SERVO_PERIOD_US           = 20000;         // 20 ms
constexpr int SERVO_MIN_PULSE_US             = 500;
constexpr int SERVO_CENTER_PULSE_US          = 1500;
constexpr int SERVO_MAX_PULSE_US             = 2500;

// SD Card SPI Pins (Conflict-free from OLED 8/9 and Servos 11-14)
constexpr gpio_num_t SD_CS_PIN    = GPIO_NUM_40;
constexpr gpio_num_t SD_MOSI_PIN  = GPIO_NUM_38;
constexpr gpio_num_t SD_CLK_PIN   = GPIO_NUM_12;
constexpr gpio_num_t SD_MISO_PIN  = GPIO_NUM_13;

// MAX98357A I2S Pins
constexpr gpio_num_t I2S_LRC_PIN  = GPIO_NUM_14;
constexpr gpio_num_t I2S_DOUT_PIN = GPIO_NUM_17;
constexpr gpio_num_t I2S_BCLK_PIN = GPIO_NUM_18;

// OLED SSD1306 (I2C Port 0)
constexpr i2c_port_num_t OLED_I2C_SRC = I2C_NUM_0;
constexpr gpio_num_t OLED_SCL_PIN = GPIO_NUM_6;
constexpr gpio_num_t OLED_SDA_PIN = GPIO_NUM_7;
constexpr uint8_t OLED_ADDR = 0x3C;

// MPU6050 IMU (I2C Port 1)
constexpr gpio_num_t MPU_SCL_PIN = GPIO_NUM_15;
constexpr gpio_num_t MPU_SDA_PIN = GPIO_NUM_16;
constexpr uint8_t MPU6050_ADDR = 0x68;

// Touch Sensors & Button (GPIO 5 avoids conflict with OLED SCL on GPIO 6)
constexpr gpio_num_t TOUCH_PINS[] = {
    GPIO_NUM_5,  // TOUCH_HEAD_PIN
    GPIO_NUM_1,  // TOUCH_BELLY_PIN
    GPIO_NUM_2,  // TOUCH_BACK_PIN
    GPIO_NUM_42  // BUTTON_PIN
};

// Change these GPIOs to match your ESP32-S3 servo wiring
constexpr gpio_num_t SERVO_PINS[MAX_MOTOR] = {
    GPIO_NUM_4, // MOTOR_HEAD
    GPIO_NUM_41, // MOTOR_ARM_LEFT
    GPIO_NUM_39, // MOTOR_ARM_RIGHT
    GPIO_NUM_47  // MOTOR_BODY
};
ApplicationESP::ApplicationESP()
    : m_rotate180(true) {
    std::memset(m_ssd1306Buffer, 0x00, sizeof(m_ssd1306Buffer));
}

ApplicationESP::~ApplicationESP() {
    stopAudioFile();
    if (m_timer60Hz) {
        esp_timer_stop(m_timer60Hz);
        esp_timer_delete(m_timer60Hz);
    }
    if (m_i2sTxHandle) {
        i2s_channel_disable(m_i2sTxHandle);
        i2s_del_channel(m_i2sTxHandle);
    }
    std::free(m_audioInBuf);
    std::free(m_audioOutBuf);
    esp_audio_dec_unregister_default();
}
// 3. Dedicated FreeRTOS task for I2C OLED & MPU6050 updates (~30 FPS)
void ApplicationESP::oledRenderTask(void *arg) {
    auto *self = static_cast<ApplicationESP *>(arg);
    while (true) {
        // Poll MPU6050 safely on I2C_NUM_1 in task context
        if (self->m_mpuHandle) {
            uint8_t reg = 0x3B;
            uint8_t data[6] = {0};
            if (i2c_master_transmit_receive(self->m_mpuHandle, &reg, 1, data, 6, 20) == ESP_OK) {
                int16_t rx = (data[0] << 8) | data[1];
                int16_t ry = (data[2] << 8) | data[3];
                int16_t rz = (data[4] << 8) | data[5];
                self->m_cachedImu[0] = rx / 16384.0f;
                self->m_cachedImu[1] = ry / 16384.0f;
                self->m_cachedImu[2] = rz / 16384.0f;
            }
        }

        // Flush SSD1306 framebuffer safely on I2C_NUM_0
        self->renderOled();
        vTaskDelay(pdMS_TO_TICKS(33)); // ~30 FPS gives I2C plenty of breathing room
    }
}

// 4. Start the task inside initRobot():
void ApplicationESP::initRobot() {
    initOled();
    // initServos();
    // initSdCard();
    // initAudioI2s();
    initMPU6050();
    initTouchSensors();
    initTimer60Hz();
    // xTaskCreatePinnedToCore(&ApplicationESP::oledRenderTask, "oled_task", 4096, this, 4, &m_oledTaskHandle, 1);
    this->printf("Robot initialized with 60Hz logic & 30Hz I2C task");
}

void ApplicationESP::initOled() {
    i2c_master_bus_handle_t i2c_bus = nullptr;
    i2c_master_bus_config_t bus_config = {};
    bus_config.clk_source = I2C_CLK_SRC_DEFAULT;
    bus_config.glitch_ignore_cnt = 7;
    bus_config.i2c_port = OLED_I2C_SRC;
    bus_config.sda_io_num = OLED_SDA_PIN;
    bus_config.scl_io_num = OLED_SCL_PIN;
    bus_config.flags.enable_internal_pullup = true;
    ESP_ERROR_CHECK(i2c_new_master_bus(&bus_config, &i2c_bus));

    esp_lcd_panel_io_handle_t io_handle = nullptr;
    esp_lcd_panel_io_i2c_config_t io_config = {};
    io_config.dev_addr = OLED_ADDR;
    io_config.scl_speed_hz = I2C_CLK_HZ;
    io_config.control_phase_bytes = 1;
    io_config.lcd_cmd_bits = 8;
    io_config.lcd_param_bits = 8;
    io_config.dc_bit_offset = 6;
    ESP_ERROR_CHECK(esp_lcd_new_panel_io_i2c(i2c_bus, &io_config, &io_handle));

    esp_lcd_panel_ssd1306_config_t ssd1306_config;
    ssd1306_config.height = static_cast<uint8_t>(getScreenHeight());
    esp_lcd_panel_dev_config_t panel_config = {};
    panel_config.bits_per_pixel = 1;
    panel_config.reset_gpio_num = GPIO_NUM_NC;
    panel_config.vendor_config = &ssd1306_config;

    ESP_ERROR_CHECK(esp_lcd_new_panel_ssd1306(io_handle, &panel_config, &m_panelHandle));
    ESP_ERROR_CHECK(esp_lcd_panel_reset(m_panelHandle));
    ESP_ERROR_CHECK(esp_lcd_panel_init(m_panelHandle));

    if (m_rotate180) {
        ESP_ERROR_CHECK(esp_lcd_panel_mirror(m_panelHandle, true, true));
    }

    ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(m_panelHandle, true));
}

void ApplicationESP::initServos() {
    // 1. Configure shared 50 Hz LEDC timer
    ledc_timer_config_t timer_conf = {};
    timer_conf.speed_mode      = SERVO_LEDC_MODE;
    timer_conf.duty_resolution = SERVO_DUTY_RES;
    timer_conf.timer_num       = SERVO_LEDC_TIMER;
    timer_conf.freq_hz         = SERVO_FREQ_HZ;
    timer_conf.clk_cfg         = LEDC_AUTO_CLK;
    ESP_ERROR_CHECK(ledc_timer_config(&timer_conf));

    // 2. Configure one LEDC channel per motor, starting at 0 deg (1500 us center)
    uint32_t centerDuty = angleToDuty(0);
    for (int i = 0; i < static_cast<int>(MAX_MOTOR); i++) {
        ledc_channel_config_t ch_conf = {};
        ch_conf.gpio_num   = SERVO_PINS[i];
        ch_conf.speed_mode = SERVO_LEDC_MODE;
        ch_conf.channel    = static_cast<ledc_channel_t>(i);
        ch_conf.intr_type  = LEDC_INTR_DISABLE;
        ch_conf.timer_sel  = SERVO_LEDC_TIMER;
        ch_conf.duty       = centerDuty;
        ch_conf.hpoint     = 0;
        ESP_ERROR_CHECK(ledc_channel_config(&ch_conf));
    }
}

uint32_t ApplicationESP::angleToDuty(int angle) const {
    // Map signed angle (0 deg = 1500 us, -90 deg = 500 us, +90 deg = 2500 us)
    int pulseUs = SERVO_CENTER_PULSE_US + (angle * 1000) / 90;
    pulseUs = max(SERVO_MIN_PULSE_US, min(pulseUs, SERVO_MAX_PULSE_US));
    return (static_cast<uint32_t>(pulseUs) * SERVO_MAX_DUTY) / SERVO_PERIOD_US;
}

void ApplicationESP::enableMotor(MOTOR motorID, bool enable) {
    int idx = static_cast<int>(motorID);
    if (idx < 0 || idx >= static_cast<int>(MAX_MOTOR)) return;

    ledc_channel_t channel = static_cast<ledc_channel_t>(idx);

    if (enable) {
    } else {
        // 0% duty stops PWM pulses so hobby servos relax / stop holding torque
        ledc_set_duty(SERVO_LEDC_MODE, channel, 0);
        ledc_update_duty(SERVO_LEDC_MODE, channel);
    }
}

void ApplicationESP::setMotorAngle(MOTOR motorID, int angle) {
    int idx = static_cast<int>(motorID);
    if (idx < 0 || idx >= static_cast<int>(MAX_MOTOR)) return;
    ledc_channel_t channel = static_cast<ledc_channel_t>(idx);
    uint32_t duty = angleToDuty(angle);
    ledc_set_duty(SERVO_LEDC_MODE, channel, duty);
    ledc_update_duty(SERVO_LEDC_MODE, channel);
}

bool ApplicationESP::isButtonPressed(TOUCH touchID) {
    int idx = static_cast<int>(touchID);
    if (idx < 0 || idx >= static_cast<int>(MAX_TOUCH)) return false;
    return gpio_get_level(TOUCH_PINS[idx]) == 1;
}

bool ApplicationESP::getImuParam(IMU imuID, float* paramArray) {
    if (IMU_HEAD == imuID && paramArray) {
        paramArray[0] = m_cachedImu[0];
        paramArray[1] = m_cachedImu[1];
        paramArray[2] = m_cachedImu[2];
        return true;
    }
    return false;
}

bool ApplicationESP::initMPU6050()
{
    i2c_master_bus_config_t bus_cfg = {};
    bus_cfg.clk_source = I2C_CLK_SRC_DEFAULT;
    bus_cfg.i2c_port = I2C_NUM_1;
    bus_cfg.scl_io_num = MPU_SCL_PIN;
    bus_cfg.sda_io_num = MPU_SDA_PIN;
    bus_cfg.glitch_ignore_cnt = 7;
    bus_cfg.flags.enable_internal_pullup = true;

    i2c_master_bus_handle_t mpu_bus = nullptr;
    if (i2c_new_master_bus(&bus_cfg, &mpu_bus) != ESP_OK)
        return false;

    i2c_device_config_t dev_cfg = {};
    dev_cfg.dev_addr_length = I2C_ADDR_BIT_LEN_7;
    dev_cfg.device_address = MPU6050_ADDR;
    dev_cfg.scl_speed_hz = 400000;
    if (i2c_master_bus_add_device(mpu_bus, &dev_cfg, &m_mpuHandle) != ESP_OK)
        return false;

    uint8_t wake_cmd[2] = {0x6B, 0x00};
    return (i2c_master_transmit(m_mpuHandle, wake_cmd, 2, 100) == ESP_OK);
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

void ApplicationESP::initTimer60Hz() {
    esp_timer_create_args_t timer_args = {};
    timer_args.callback = &ApplicationESP::onTimer60Hz;
    timer_args.arg = this;
    timer_args.dispatch_method = ESP_TIMER_TASK;
    timer_args.name = "oled_60hz";

    ESP_ERROR_CHECK(esp_timer_create(&timer_args, &m_timer60Hz));
    ESP_ERROR_CHECK(esp_timer_start_periodic(m_timer60Hz, TIMER_60HZ_US));
}

// Runs independently every 16.67ms (60Hz)
void ApplicationESP::onTimer60Hz(void *arg) {
    auto *self = static_cast<ApplicationESP *>(arg);
    self->executeTimeLoop();
    // self->executeMotionLoop();
    // self->executeAudioLoop();
    self->executeOledLoop();
    self->executeInputLoop();
}

void ApplicationESP::renderOled() {
    if (!m_panelHandle) return;

    const unsigned char *src = getScreenData();
    const int width = getScreenWidth();
    const int height = getScreenHeight();
    if (!src) return;

    std::memset(m_ssd1306Buffer, 0x00, sizeof(m_ssd1306Buffer));

    const int srcBytesPerRow = width / 8;
    for (int page = 0; page < (height / 8); page++) {
        int baseY = page * 8;
        int dstRowOffset = page * width;

        for (int bit = 0; bit < 8; bit++) {
            int y = baseY + bit;
            uint8_t dstMask = 1 << bit;
            const unsigned char *srcRow = src + (y * srcBytesPerRow);

            for (int byteCol = 0; byteCol < srcBytesPerRow; byteCol++) {
                uint8_t srcByte = srcRow[byteCol];
                if (srcByte == 0) continue;

                int baseX = byteCol * 8;
                if (srcByte & 0x80) m_ssd1306Buffer[dstRowOffset + baseX + 0] |= dstMask;
                if (srcByte & 0x40) m_ssd1306Buffer[dstRowOffset + baseX + 1] |= dstMask;
                if (srcByte & 0x20) m_ssd1306Buffer[dstRowOffset + baseX + 2] |= dstMask;
                if (srcByte & 0x10) m_ssd1306Buffer[dstRowOffset + baseX + 3] |= dstMask;
                if (srcByte & 0x08) m_ssd1306Buffer[dstRowOffset + baseX + 4] |= dstMask;
                if (srcByte & 0x04) m_ssd1306Buffer[dstRowOffset + baseX + 5] |= dstMask;
                if (srcByte & 0x02) m_ssd1306Buffer[dstRowOffset + baseX + 6] |= dstMask;
                if (srcByte & 0x01) m_ssd1306Buffer[dstRowOffset + baseX + 7] |= dstMask;
            }
        }
    }

    esp_lcd_panel_draw_bitmap(m_panelHandle, 0, 0, width, height, m_ssd1306Buffer);
}

int ApplicationESP::printf(const char *fmt, ...) {
    char buf[256];
    va_list args;
    va_start(args, fmt);
    int len = vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);

    if (len > 0) {
        ESP_LOGI(TAG, "%s", buf);
    }
    return len;
}

void ApplicationESP::msleep(int millis) {
    if (millis > 0) {
        vTaskDelay(pdMS_TO_TICKS(millis));
    }
}

long ApplicationESP::getSystemTime() {
    return static_cast<long>(esp_timer_get_time() / 1000ULL);
}

void ApplicationESP::enableHardwareTimer(bool enable) {
    if (!m_timer60Hz) return;
    if (enable) {
        if (!esp_timer_is_active(m_timer60Hz)) {
            esp_timer_start_periodic(m_timer60Hz, TIMER_60HZ_US);
        }
    } else {
        if (esp_timer_is_active(m_timer60Hz)) {
            esp_timer_stop(m_timer60Hz);
        }
    }
}

void ApplicationESP::initSdCard() {
    esp_vfs_fat_sdmmc_mount_config_t mount_config;
    mount_config.format_if_mount_failed = false;
    mount_config.max_files = 5;
    mount_config.allocation_unit_size = 16 * 1024;
    sdmmc_card_t *card = nullptr;
    sdmmc_host_t host = SDSPI_HOST_DEFAULT();

    spi_bus_config_t bus_cfg = {};
    bus_cfg.mosi_io_num = SD_MOSI_PIN;
    bus_cfg.miso_io_num = SD_MISO_PIN;
    bus_cfg.sclk_io_num = SD_CLK_PIN;
    bus_cfg.quadwp_io_num = -1;
    bus_cfg.quadhd_io_num = -1;
    bus_cfg.max_transfer_sz = 4096;

    if (spi_bus_initialize(static_cast<spi_host_device_t>(host.slot), &bus_cfg, SDSPI_DEFAULT_DMA) != ESP_OK) {
        ESP_LOGE(TAG, "Failed to init SPI bus for SD card");
        return;
    }

    sdspi_device_config_t slot_config = SDSPI_DEVICE_CONFIG_DEFAULT();
    slot_config.gpio_cs = SD_CS_PIN;
    slot_config.host_id = static_cast<spi_host_device_t>(host.slot);

    esp_err_t ret = esp_vfs_fat_sdspi_mount("/sdcard", &host, &slot_config, &mount_config, &card);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to mount SD card (%s)", esp_err_to_name(ret));
    } else {
        ESP_LOGI(TAG, "SD card mounted at /sdcard");
    }
}

void ApplicationESP::initAudioI2s() {
    esp_audio_dec_register_default();
    m_audioInBuf = static_cast<uint8_t*>(std::malloc(m_audioInBufSize));
    m_audioOutBuf = static_cast<uint8_t*>(std::malloc(m_audioOutBufSize));

    i2s_chan_config_t chan_cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
    chan_cfg.auto_clear = true;
    chan_cfg.dma_desc_num = 8;
    chan_cfg.dma_frame_num = 512;
    ESP_ERROR_CHECK(i2s_new_channel(&chan_cfg, &m_i2sTxHandle, nullptr));

    i2s_std_config_t std_cfg = {
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(44100),
        .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO),
        .gpio_cfg = {
            .mclk = I2S_GPIO_UNUSED,
            .bclk = I2S_BCLK_PIN,
            .ws = I2S_LRC_PIN,
            .dout = I2S_DOUT_PIN,
            .din = I2S_GPIO_UNUSED,
            .invert_flags = { .mclk_inv = false, .bclk_inv = false, .ws_inv = false },
        },
    };
    ESP_ERROR_CHECK(i2s_channel_init_std_mode(m_i2sTxHandle, &std_cfg));
    ESP_ERROR_CHECK(i2s_channel_enable(m_i2sTxHandle));
}

void ApplicationESP::updateI2sClock(uint32_t sampleRate, uint8_t channels) {
    if (!m_i2sTxHandle) return;
    i2s_channel_disable(m_i2sTxHandle);

    i2s_std_clk_config_t clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(sampleRate);
    i2s_std_slot_config_t slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(
        I2S_DATA_BIT_WIDTH_16BIT,
        (channels == 1) ? I2S_SLOT_MODE_MONO : I2S_SLOT_MODE_STEREO
    );

    i2s_channel_reconfig_std_clock(m_i2sTxHandle, &clk_cfg);
    i2s_channel_reconfig_std_slot(m_i2sTxHandle, &slot_cfg);
    i2s_channel_enable(m_i2sTxHandle);
}

bool ApplicationESP::startAudioFile(const char* filePath) {
    stopAudioFile();

    m_audioFile = std::fopen(filePath, "rb");
    if (!m_audioFile) {
        ESP_LOGE(TAG, "Failed to open %s", filePath);
        return false;
    }

    esp_audio_simple_dec_cfg_t cfg;
    cfg.dec_type = ESP_AUDIO_SIMPLE_DEC_TYPE_MP3;
    cfg.use_frame_dec = false;

    if (esp_audio_simple_dec_open(&cfg, &m_decHandle) != ESP_AUDIO_ERR_OK) {
        std::fclose(m_audioFile);
        m_audioFile = nullptr;
        return false;
    }

    m_audioInBytesLeft = 0;
    m_audioInOffset = 0;
    m_i2sConfigured = false;
    m_audioEof = false;
    return true;
}

int ApplicationESP::stepAudioDecode() {
    if (!m_audioFile || !m_decHandle || !m_i2sTxHandle) {
        return -1;
    }

    // 1. Refill compressed MP3 buffer from SD card when below 50%
    if (!m_audioEof && m_audioInBytesLeft < (m_audioInBufSize / 2)) {
        if (m_audioInBytesLeft > 0 && m_audioInOffset > 0) {
            std::memmove(m_audioInBuf, m_audioInBuf + m_audioInOffset, m_audioInBytesLeft);
        }
        m_audioInOffset = 0;
        size_t bytesRead = std::fread(m_audioInBuf + m_audioInBytesLeft, 1,
                                      m_audioInBufSize - m_audioInBytesLeft, m_audioFile);
        if (bytesRead == 0) {
            m_audioEof = true;
        } else {
            m_audioInBytesLeft += bytesRead;
        }
    }

    // 2. Decode one MP3 frame
    esp_audio_simple_dec_raw_t raw;
    raw.buffer = m_audioInBuf + m_audioInOffset;
    raw.len = static_cast<uint32_t>(m_audioInBytesLeft);
    raw.eos = m_audioEof;
    esp_audio_simple_dec_out_t outFrame;
    outFrame.buffer = m_audioOutBuf;
    outFrame.len = static_cast<uint32_t>(m_audioOutBufSize);

    esp_audio_err_t ret = esp_audio_simple_dec_process(m_decHandle, &raw, &outFrame);
    if (ret == ESP_AUDIO_ERR_BUFF_NOT_ENOUGH) {
        m_audioOutBufSize = outFrame.needed_size;
        m_audioOutBuf = static_cast<uint8_t*>(std::realloc(m_audioOutBuf, m_audioOutBufSize));
        return 1; // Retry with resized buffer on next tick
    }
    if (ret != ESP_AUDIO_ERR_OK) {
        ESP_LOGE(TAG, "MP3 decode error: %d", ret);
        return -1;
    }

    m_audioInOffset += raw.consumed;
    m_audioInBytesLeft -= raw.consumed;

    // 3. Configure I2S clock on first decoded frame
    if (!m_i2sConfigured && outFrame.decoded_size > 0) {
        esp_audio_simple_dec_info_t info;
        if (esp_audio_simple_dec_get_info(m_decHandle, &info) == ESP_AUDIO_ERR_OK) {
            updateI2sClock(info.sample_rate, info.channel);
            m_i2sConfigured = true;
        }
    }

    // 4. Stream PCM samples to MAX98357A via I2S DMA
    if (outFrame.decoded_size > 0) {
        size_t written = 0;
        i2s_channel_write(m_i2sTxHandle, outFrame.buffer, outFrame.decoded_size,
                          &written, pdMS_TO_TICKS(20));
    }

    // 5. Return 0 when end-of-stream is reached
    if (m_audioEof && outFrame.decoded_size == 0 && m_audioInBytesLeft == 0) {
        return 0;
    }

    return 1;
}

void ApplicationESP::stopAudioFile() {
    if (m_audioFile) {
        std::fclose(m_audioFile);
        m_audioFile = nullptr;
    }
    if (m_decHandle) {
        esp_audio_simple_dec_close(m_decHandle);
        m_decHandle = nullptr;
    }
}