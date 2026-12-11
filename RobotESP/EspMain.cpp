#ifdef ROBOT_PLATFORM
#include "ApplicationESP.h"

extern "C" void app_main(void)
{
    static ApplicationESP robot(I2C_NUM_0, GPIO_NUM_8, GPIO_NUM_9, 0x3C, true);
    robot.initRobot(); // Initializes OLED and starts the 60 Hz timer

    while (true)
    {
        // Run main state machine & motion updates
        robot.loop();
        robot.msleep(30); // Yield 30 ms to FreeRTOS watchdog & lower-priority tasks
    }
}
#else
#include <cstdio>
#include <cstring>
#include <cmath>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "driver/ledc.h"
#include "driver/i2c_master.h"
#include "driver/i2s_std.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_vendor.h"
#include "esp_lcd_panel_ops.h"
#include "esp_log.h"

static const char *TAG = "HW_DIAG";

// ================= PIN DEFINITIONS =================
// Servos
constexpr int NUM_SERVOS = 4;
constexpr int SERVO_PINS[NUM_SERVOS] = {4, 39, 41, 47};
constexpr ledc_channel_t SERVO_CHANNELS[NUM_SERVOS] = {
    LEDC_CHANNEL_0, LEDC_CHANNEL_1, LEDC_CHANNEL_2, LEDC_CHANNEL_3};

// OLED SSD1306 (I2C Port 0)
constexpr gpio_num_t OLED_SCL_PIN = GPIO_NUM_6;
constexpr gpio_num_t OLED_SDA_PIN = GPIO_NUM_7;
constexpr uint8_t OLED_ADDR = 0x3C;

// MPU6050 IMU (I2C Port 1)
constexpr gpio_num_t MPU_SCL_PIN = GPIO_NUM_15;
constexpr gpio_num_t MPU_SDA_PIN = GPIO_NUM_16;
constexpr uint8_t MPU6050_ADDR = 0x68;

// Touch Sensors & Button (GPIO 5 replaces conflicting GPIO 6)
constexpr gpio_num_t TOUCH_PINS[3] = {GPIO_NUM_5, GPIO_NUM_1, GPIO_NUM_2};
constexpr gpio_num_t BUTTON_PIN = GPIO_NUM_42;

// I2S Audio MAX98357A
constexpr gpio_num_t I2S_LRC_PIN = GPIO_NUM_14;
constexpr gpio_num_t I2S_DIN_PIN = GPIO_NUM_17;
constexpr gpio_num_t I2S_BCLK_PIN = GPIO_NUM_18;

// ================= SHARED STATE =================
enum class FaceState
{
    NEUTRAL,
    HAPPY,
    LOOK_LEFT,
    LOOK_RIGHT,
    SURPRISED,
    DIZZY
};
static volatile FaceState current_face = FaceState::NEUTRAL;
static volatile int tilt_offset_x = 0;
static volatile int tilt_offset_y = 0;
static volatile int active_servo_test = -1; // -1 = idle, 0..3 = wave specific servo

// ================= OLED FRAMEBUFFER =================
constexpr int OLED_W = 128;
constexpr int OLED_H = 64;
static esp_lcd_panel_handle_t panel_handle = nullptr;
static uint8_t fb[OLED_W * OLED_H / 8];

void fb_clear() { memset(fb, 0, sizeof(fb)); }

void fb_pixel(int x, int y, bool on = true)
{
    if (x < 0 || x >= OLED_W || y < 0 || y >= OLED_H)
        return;
    if (on)
        fb[(y / 8) * OLED_W + x] |= (1 << (y % 8));
    else
        fb[(y / 8) * OLED_W + x] &= ~(1 << (y % 8));
}

void fb_round_rect(int x0, int y0, int w, int h, int r)
{
    for (int y = y0; y < y0 + h; y++)
    {
        for (int x = x0; x < x0 + w; x++)
        {
            int dx = (x < x0 + r) ? (x0 + r - x) : ((x >= x0 + w - r) ? (x - (x0 + w - r - 1)) : 0);
            int dy = (y < y0 + r) ? (y0 + r - y) : ((y >= y0 + h - r) ? (y - (y0 + h - r - 1)) : 0);
            if (dx * dx + dy * dy <= r * r)
                fb_pixel(x, y, true);
        }
    }
}

void fb_happy_arch(int cx, int cy, int r, int thick)
{
    for (int y = cy - r; y <= cy; y++)
    {
        for (int x = cx - r; x <= cx + r; x++)
        {
            int d2 = (x - cx) * (x - cx) + (y - cy) * (y - cy);
            if (d2 <= r * r && d2 >= (r - thick) * (r - thick))
                fb_pixel(x, y, true);
        }
    }
}

void fb_draw_x(int cx, int cy, int size)
{
    for (int i = -size; i <= size; i++)
    {
        for (int t = -1; t <= 1; t++)
        {
            fb_pixel(cx + i + t, cy + i, true);
            fb_pixel(cx + i + t, cy - i, true);
        }
    }
}

void init_oled()
{
    i2c_master_bus_config_t bus_cfg = {};
    bus_cfg.clk_source = I2C_CLK_SRC_DEFAULT;
    bus_cfg.i2c_port = I2C_NUM_0;
    bus_cfg.scl_io_num = OLED_SCL_PIN;
    bus_cfg.sda_io_num = OLED_SDA_PIN;
    bus_cfg.glitch_ignore_cnt = 7;
    bus_cfg.flags.enable_internal_pullup = true;

    i2c_master_bus_handle_t bus_handle = nullptr;
    ESP_ERROR_CHECK(i2c_new_master_bus(&bus_cfg, &bus_handle));

    esp_lcd_panel_io_handle_t io_handle = nullptr;
    esp_lcd_panel_io_i2c_config_t io_cfg = {};
    io_cfg.dev_addr = OLED_ADDR;
    io_cfg.scl_speed_hz = 400000;
    io_cfg.control_phase_bytes = 1;
    io_cfg.lcd_cmd_bits = 8;
    io_cfg.lcd_param_bits = 8;
    io_cfg.dc_bit_offset = 6;
    ESP_ERROR_CHECK(esp_lcd_new_panel_io_i2c(bus_handle, &io_cfg, &io_handle));

    esp_lcd_panel_dev_config_t panel_cfg = {};
    panel_cfg.bits_per_pixel = 1;
    panel_cfg.reset_gpio_num = GPIO_NUM_NC;
    ESP_ERROR_CHECK(esp_lcd_new_panel_ssd1306(io_handle, &panel_cfg, &panel_handle));
    ESP_ERROR_CHECK(esp_lcd_panel_reset(panel_handle));
    ESP_ERROR_CHECK(esp_lcd_panel_init(panel_handle));
    ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(panel_handle, true));
}

// ================= I2S AUDIO (MAX98357A) =================
static i2s_chan_handle_t tx_chan = nullptr;
constexpr int SAMPLE_RATE = 16000;

void init_audio()
{
    i2s_chan_config_t chan_cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
    ESP_ERROR_CHECK(i2s_new_channel(&chan_cfg, &tx_chan, nullptr));

    i2s_std_config_t std_cfg = {};
    std_cfg.clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(SAMPLE_RATE);
    std_cfg.slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO);
    std_cfg.gpio_cfg.mclk = I2S_GPIO_UNUSED;
    std_cfg.gpio_cfg.bclk = I2S_BCLK_PIN;
    std_cfg.gpio_cfg.ws = I2S_LRC_PIN;
    std_cfg.gpio_cfg.dout = I2S_DIN_PIN;
    std_cfg.gpio_cfg.din = I2S_GPIO_UNUSED;

    ESP_ERROR_CHECK(i2s_channel_init_std_mode(tx_chan, &std_cfg));
    ESP_ERROR_CHECK(i2s_channel_enable(tx_chan));
}

void play_tone(float freq_hz, int duration_ms, float volume = 0.25f)
{
    if (!tx_chan)
        return;
    int total_samples = (SAMPLE_RATE * duration_ms) / 1000;
    int16_t buffer[256];
    size_t bytes_written = 0;

    for (int i = 0; i < total_samples; i += 256)
    {
        int chunk = (total_samples - i < 256) ? (total_samples - i) : 256;
        for (int j = 0; j < chunk; j++)
        {
            float t = static_cast<float>(i + j) / SAMPLE_RATE;
            // Apply quick fade-out to avoid speaker pop
            float env = 1.0f - (static_cast<float>(i + j) / total_samples);
            buffer[j] = static_cast<int16_t>(sinf(2.0f * M_PI * freq_hz * t) * 32767.0f * volume * env);
        }
        i2s_channel_write(tx_chan, buffer, chunk * sizeof(int16_t), &bytes_written, portMAX_DELAY);
    }
}

// ================= MPU6050 IMU (I2C PORT 1) =================
static i2c_master_dev_handle_t mpu_dev = nullptr;

bool init_mpu6050()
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
    if (i2c_master_bus_add_device(mpu_bus, &dev_cfg, &mpu_dev) != ESP_OK)
        return false;

    // Wake up MPU6050 (Write 0x00 to PWR_MGMT_1 register 0x6B)
    uint8_t wake_cmd[2] = {0x6B, 0x00};
    if (i2c_master_transmit(mpu_dev, wake_cmd, 2, 100) != ESP_OK)
    {
        ESP_LOGE(TAG, "MPU6050 not detected on SCL:15, SDA:16!");
        return false;
    }
    ESP_LOGI(TAG, "MPU6050 initialized.");
    return true;
}

void read_mpu6050(float &ax, float &ay, float &az)
{
    uint8_t reg = 0x3B; // ACCEL_XOUT_H
    uint8_t data[6] = {0};
    if (i2c_master_transmit_receive(mpu_dev, &reg, 1, data, 6, 50) == ESP_OK)
    {
        int16_t raw_x = (data[0] << 8) | data[1];
        int16_t raw_y = (data[2] << 8) | data[3];
        int16_t raw_z = (data[4] << 8) | data[5];
        ax = raw_x / 16384.0f;
        ay = raw_y / 16384.0f;
        az = raw_z / 16384.0f;
    }
}

// ================= SERVOS =================
void init_servos()
{
    ledc_timer_config_t t_cfg = {};
    t_cfg.speed_mode = LEDC_LOW_SPEED_MODE;
    t_cfg.timer_num = LEDC_TIMER_0;
    t_cfg.duty_resolution = LEDC_TIMER_14_BIT;
    t_cfg.freq_hz = 50;
    t_cfg.clk_cfg = LEDC_AUTO_CLK;
    ESP_ERROR_CHECK(ledc_timer_config(&t_cfg));

    for (int i = 0; i < NUM_SERVOS; i++)
    {
        ledc_channel_config_t c_cfg = {};
        c_cfg.speed_mode = LEDC_LOW_SPEED_MODE;
        c_cfg.channel = SERVO_CHANNELS[i];
        c_cfg.timer_sel = LEDC_TIMER_0;
        c_cfg.gpio_num = SERVO_PINS[i];
        c_cfg.duty = (1500 * 16383) / 20000; // 90 deg
        ESP_ERROR_CHECK(ledc_channel_config(&c_cfg));
    }
}

void set_servo_angle(int idx, float angle)
{
    if (angle < 0.0f)
        angle = 0.0f;
    if (angle > 180.0f)
        angle = 180.0f;
    uint32_t pulse = 500 + static_cast<uint32_t>((angle / 180.0f) * 2000.0f);
    ledc_set_duty(LEDC_LOW_SPEED_MODE, SERVO_CHANNELS[idx], (pulse * 16383) / 20000);
    ledc_update_duty(LEDC_LOW_SPEED_MODE, SERVO_CHANNELS[idx]);
}

void wave_single_servo(int idx)
{
    for (float a = 90; a <= 140; a += 4)
    {
        set_servo_angle(idx, a);
        vTaskDelay(pdMS_TO_TICKS(10));
    }
    for (float a = 140; a >= 40; a -= 4)
    {
        set_servo_angle(idx, a);
        vTaskDelay(pdMS_TO_TICKS(10));
    }
    for (float a = 40; a <= 90; a += 4)
    {
        set_servo_angle(idx, a);
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

// ================= FREERTOS TASKS =================
void oled_task(void *pv)
{
    int blink = 0;
    while (true)
    {
        fb_clear();
        int ox = tilt_offset_x;
        int oy = tilt_offset_y;

        if (current_face == FaceState::HAPPY)
        {
            fb_happy_arch(38 + ox, 38 + oy, 15, 4);
            fb_happy_arch(90 + ox, 38 + oy, 15, 4);
        }
        else if (current_face == FaceState::DIZZY)
        {
            fb_draw_x(38 + ox, 32 + oy, 10);
            fb_draw_x(90 + ox, 32 + oy, 10);
        }
        else if (current_face == FaceState::SURPRISED)
        {
            fb_round_rect(22 + ox, 14 + oy, 30, 36, 12);
            fb_round_rect(76 + ox, 14 + oy, 30, 36, 12);
        }
        else
        {
            int look = (current_face == FaceState::LOOK_LEFT) ? -10 : (current_face == FaceState::LOOK_RIGHT) ? 10
                                                                                                              : 0;
            blink = (blink + 1) % 95;
            int h = (blink > 90) ? 4 : 26;
            int r = (h > 6) ? 6 : 1;
            fb_round_rect(25 + ox + look, 32 - h / 2 + oy, 24, h, r);
            fb_round_rect(79 + ox + look, 32 - h / 2 + oy, 24, h, r);
        }
        esp_lcd_panel_draw_bitmap(panel_handle, 0, 0, OLED_W, OLED_H, fb);
        vTaskDelay(pdMS_TO_TICKS(33));
    }
}
void servo_task(void *pv)
{
    // Boot test: wave all 4 servos sequentially once
    vTaskDelay(pdMS_TO_TICKS(500));
    for (int i = 0; i < NUM_SERVOS; i++)
    {
        ESP_LOGI(TAG, "Boot check: Servo %d (GPIO %d)", i + 1, SERVO_PINS[i]);
        wave_single_servo(i);
    }
    // Afterward, wave specific servo on sensor trigger
    while (true)
    {
        if (active_servo_test >= 0 && active_servo_test < NUM_SERVOS)
        {
            int idx = active_servo_test;
            wave_single_servo(idx);
            active_servo_test = -1;
            current_face = FaceState::NEUTRAL;
        }
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}
void sensors_and_audio_task(void *pv)
{
    // Configure 3 Touch Pins (Active HIGH)
    for (int i = 0; i < 3; i++)
    {
        gpio_reset_pin(TOUCH_PINS[i]);
        gpio_set_direction(TOUCH_PINS[i], GPIO_MODE_INPUT);
        gpio_set_pull_mode(TOUCH_PINS[i], GPIO_PULLDOWN_ONLY);
    }
    // Configure Button Pin (Active LOW with internal pull-up)
    gpio_reset_pin(BUTTON_PIN);
    gpio_set_direction(BUTTON_PIN, GPIO_MODE_INPUT);
    gpio_set_pull_mode(BUTTON_PIN, GPIO_PULLUP_ONLY);
    bool mpu_ok = init_mpu6050();
    float ax = 0, ay = 0, az = 1.0f;
    while (true)
    {
        // 1. Check Touch Sensors
        if (gpio_get_level(TOUCH_PINS[0]) == 1)
        {
            ESP_LOGI(TAG, "Touch 1 (GPIO %d) triggered!", TOUCH_PINS[0]);
            current_face = FaceState::HAPPY;
            active_servo_test = 0;
            play_tone(523.25f, 120); // C5
            play_tone(659.25f, 150); // E5
            vTaskDelay(pdMS_TO_TICKS(300));
        }
        else if (gpio_get_level(TOUCH_PINS[1]) == 1)
        {
            ESP_LOGI(TAG, "Touch 2 (GPIO 1) triggered!");
            current_face = FaceState::LOOK_LEFT;
            active_servo_test = 1;
            play_tone(587.33f, 150); // D5
            vTaskDelay(pdMS_TO_TICKS(300));
        }
        else if (gpio_get_level(TOUCH_PINS[2]) == 1)
        {
            ESP_LOGI(TAG, "Touch 3 (GPIO 2) triggered!");
            current_face = FaceState::LOOK_RIGHT;
            active_servo_test = 2;
            play_tone(659.25f, 150); // E5
            vTaskDelay(pdMS_TO_TICKS(300));
        }
        // 2. Check Button on GPIO 42
        if (gpio_get_level(BUTTON_PIN) == 0)
        {
            ESP_LOGI(TAG, "Button (GPIO 42) pressed!");
            current_face = FaceState::SURPRISED;
            active_servo_test = 3;
            play_tone(880.0f, 100);  // A5
            play_tone(1046.5f, 180); // C6
            vTaskDelay(pdMS_TO_TICKS(300));
        }
        // 3. Poll MPU6050 Tilt & Shake
        if (mpu_ok)
        {
            read_mpu6050(ax, ay, az);
            tilt_offset_x = static_cast<int>(ay * 12.0f);
            tilt_offset_y = static_cast<int>(ax * 8.0f);
            float total_g = sqrtf(ax * ax + ay * ay + az * az);
            if (total_g > 1.8f)
            {
                ESP_LOGW(TAG, "MPU6050 Shake detected! (%.2f g)", total_g);
                current_face = FaceState::DIZZY;
                play_tone(220.0f, 200);
                vTaskDelay(pdMS_TO_TICKS(500));
                current_face = FaceState::NEUTRAL;
            }
        }
        vTaskDelay(pdMS_TO_TICKS(30));
    }
}
extern "C" void app_main(void)
{
    init_oled();
    init_servos();
    init_audio();
    // Startup melody to verify MAX98357A speaker immediately
    play_tone(440.0f, 100);
    play_tone(554.37f, 100);
    play_tone(659.25f, 150);
    xTaskCreate(oled_task, "oled_task", 4096, nullptr, 5, nullptr);
    xTaskCreate(servo_task, "servo_task", 4096, nullptr, 5, nullptr);
    xTaskCreate(sensors_and_audio_task, "sensor_task", 4096, nullptr, 5, nullptr);
}
#endif
