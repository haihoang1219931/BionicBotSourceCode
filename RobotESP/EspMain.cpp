// #define ROBOT_PLATFORM
#ifdef ROBOT_PLATFORM
#include "ApplicationESP.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "MAIN_TEST";

// Keep ApplicationESP instance in static/heap memory (not on app_main's small stack)
static ApplicationESP *robotApp = nullptr;

extern "C" void app_main(void)
{
    ESP_LOGI(TAG, "Starting ApplicationESP MP3 SD Card Test...");

    robotApp = new ApplicationESP();
    robotApp->initRobot();

    // Give tasks a brief moment to settle
    vTaskDelay(pdMS_TO_TICKS(500));

    // Scan /sdcard for all .mp3 files and play them sequentially
    robotApp->playAllAudioFiles("/sdcard", 300);

    ESP_LOGI(TAG, "Playlist test complete. Robot tasks remain active.");
    while (true)
    {
        vTaskDelay(pdMS_TO_TICKS(1000));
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
#include "esp_random.h"
#include "esp_timer.h"
#include "esp_log.h"
#include "EilikFaces.h"

static const char *TAG = "EILIK_FULL";

// ================= PIN DEFINITIONS =================
constexpr int NUM_SERVOS = 4;
// Servo 0: Left Arm, Servo 1: Right Arm, Servo 2: Head Tilt, Servo 3: Body Turn
constexpr int SERVO_PINS[NUM_SERVOS] = {11, 12, 13, 14};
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

// Touch Sensors & Button (GPIO 5 avoids conflict with OLED SCL on GPIO 6)
constexpr gpio_num_t TOUCH_HEAD_PIN = GPIO_NUM_5;
constexpr gpio_num_t TOUCH_BELLY_PIN = GPIO_NUM_1;
constexpr gpio_num_t TOUCH_BACK_PIN = GPIO_NUM_2;
constexpr gpio_num_t BUTTON_PIN = GPIO_NUM_42;

// I2S Audio MAX98357A
constexpr gpio_num_t I2S_LRC_PIN = GPIO_NUM_14;
constexpr gpio_num_t I2S_DIN_PIN = GPIO_NUM_17;
constexpr gpio_num_t I2S_BCLK_PIN = GPIO_NUM_18;

// ================= EILIK ENGINE STATES =================
enum class Emotion
{
    SLEEPING = 0,
    NORMAL,
    HAPPY,
    ANGRY,
    UPSET
};

enum class Interaction
{
    PET_HEAD,
    RUB_BELLY,
    RUB_BACK,
    HIT_HEAD
};

enum class MotionChoreography
{
    NONE = 0,
    STARTUP_SEQ,
    HAPPY_DANCE,
    ANGRY_PUFF,
    UPSET_SLUMP,
    CALM_SIGH,
    IDLE_GLANCE,
    SHOOTING_BURST // <-- NEW
};

static volatile bool robot_running = false;
static volatile Emotion current_emotion = Emotion::SLEEPING;
static volatile FacePreset current_face = FacePreset::NORMAL;
static volatile MotionChoreography pending_motion = MotionChoreography::NONE;
static volatile uint8_t hold_progress_pct = 0; // 0..100 for 3s hold bar

static float current_angles[NUM_SERVOS] = {90.0f, 90.0f, 90.0f, 90.0f};
static volatile int tilt_offset_x = 0;
static volatile int tilt_offset_y = 0;
static volatile int idle_look_x = 0;
static volatile int64_t last_interaction_ms = 0;

int64_t millis()
{
    return esp_timer_get_time() / 1000;
}

uint32_t rand_range(uint32_t max_exclusive)
{
    return (max_exclusive == 0) ? 0 : (esp_random() % max_exclusive);
}

// ================= OLED & AUDIO INIT =================
static esp_lcd_panel_handle_t panel_handle = nullptr;
static uint8_t fb[EilikFaceRenderer::W * EilikFaceRenderer::H / 8];
static i2s_chan_handle_t tx_chan = nullptr;
constexpr int SAMPLE_RATE = 16000;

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
    ESP_ERROR_CHECK(esp_lcd_panel_mirror(panel_handle, true, true));
    ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(panel_handle, true));
}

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

// Frequency-gliding Eilik voice synthesizer
void play_chirp(float start_hz, float end_hz, int duration_ms, float volume = 0.22f)
{
    if (!tx_chan)
        return;
    int total_samples = (SAMPLE_RATE * duration_ms) / 1000;
    int16_t buffer[256];
    size_t bytes_written = 0;
    float phase = 0.0f;

    for (int i = 0; i < total_samples; i += 256)
    {
        int chunk = (total_samples - i < 256) ? (total_samples - i) : 256;
        for (int j = 0; j < chunk; j++)
        {
            float progress = static_cast<float>(i + j) / total_samples;
            float freq = start_hz + (end_hz - start_hz) * progress;
            phase += (2.0f * M_PI * freq) / SAMPLE_RATE;
            // Soft attack & release envelope to eliminate clicks
            float env = sinf(M_PI * progress);
            buffer[j] = static_cast<int16_t>(sinf(phase) * 32767.0f * volume * env);
        }
        i2s_channel_write(tx_chan, buffer, chunk * sizeof(int16_t), &bytes_written, portMAX_DELAY);
    }
}
void play_laser_shot() {
    play_chirp(1500.0f, 180.0f, 110, 0.28f);
}
void play_eilik_voice(Emotion emo)
{
    switch (emo)
    {
    case Emotion::HAPPY:
        play_chirp(520.0f, 780.0f, 90);
        play_chirp(660.0f, 980.0f, 110);
        play_chirp(880.0f, 1180.0f, 130);
        break;
    case Emotion::ANGRY:
        play_chirp(240.0f, 160.0f, 130);
        play_chirp(210.0f, 140.0f, 160);
        break;
    case Emotion::UPSET:
        play_chirp(480.0f, 340.0f, 150);
        play_chirp(360.0f, 260.0f, 220);
        break;
    case Emotion::NORMAL:
    default:
        play_chirp(440.0f, 580.0f, 90);
        play_chirp(580.0f, 520.0f, 100);
        break;
    }
}
void trigger_shooting_mode() {
    current_face = FacePreset::SHOOTING_GUN;
    last_interaction_ms = millis();
    pending_motion = MotionChoreography::SHOOTING_BURST;
    ESP_LOGI(TAG, ">>> PEW PEW! SHOOTING MODE <<<");
}
// ================= MPU6050 IMU =================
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

    uint8_t wake_cmd[2] = {0x6B, 0x00};
    return (i2c_master_transmit(mpu_dev, wake_cmd, 2, 100) == ESP_OK);
}

void read_mpu6050(float &ax, float &ay, float &az)
{
    uint8_t reg = 0x3B;
    uint8_t data[6] = {0};
    if (i2c_master_transmit_receive(mpu_dev, &reg, 1, data, 6, 50) == ESP_OK)
    {
        int16_t rx = (data[0] << 8) | data[1];
        int16_t ry = (data[2] << 8) | data[3];
        int16_t rz = (data[4] << 8) | data[5];
        ax = rx / 16384.0f;
        ay = ry / 16384.0f;
        az = rz / 16384.0f;
    }
}

// ================= GENTLE COSINE SERVO ENGINE =================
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
        c_cfg.duty = 0; // Unpowered while sleeping
        ESP_ERROR_CHECK(ledc_channel_config(&c_cfg));
    }
}

void write_servo_raw(int idx, float angle)
{
    if (angle < 10.0f)
        angle = 10.0f;
    if (angle > 170.0f)
        angle = 170.0f;
    current_angles[idx] = angle;
    uint32_t pulse = 500 + static_cast<uint32_t>((angle / 180.0f) * 2000.0f);
    ledc_set_duty(LEDC_LOW_SPEED_MODE, SERVO_CHANNELS[idx], (pulse * 16383) / 20000);
    ledc_update_duty(LEDC_LOW_SPEED_MODE, SERVO_CHANNELS[idx]);
}

void smooth_move(int idx, float target_angle, int duration_ms)
{
    float start_angle = current_angles[idx];
    int steps = duration_ms / 20;
    if (steps < 1)
        steps = 1;
    for (int s = 1; s <= steps; s++)
    {
        float t = static_cast<float>(s) / steps;
        float ease = 0.5f * (1.0f - cosf(M_PI * t));
        write_servo_raw(idx, start_angle + (target_angle - start_angle) * ease);
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}

// Move two servos simultaneously with cosine ease-in/out
void smooth_move_dual(int idx1, float target1, int idx2, float target2, int duration_ms)
{
    float s1 = current_angles[idx1];
    float s2 = current_angles[idx2];
    int steps = duration_ms / 20;
    if (steps < 1)
        steps = 1;
    for (int s = 1; s <= steps; s++)
    {
        float t = static_cast<float>(s) / steps;
        float ease = 0.5f * (1.0f - cosf(M_PI * t));
        write_servo_raw(idx1, s1 + (target1 - s1) * ease);
        write_servo_raw(idx2, s2 + (target2 - s2) * ease);
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}
void gentle_wave_single(int idx, float swing = 22.0f, int half_ms = 240)
{
    smooth_move(idx, 90.0f + swing, half_ms);
    smooth_move(idx, 90.0f - swing, half_ms * 2);
    smooth_move(idx, 90.0f, half_ms);
}
// ================= PICK RICH EXPRESSION FOR STATE =================
FacePreset pick_preset_for_emotion(Emotion emo)
{
    switch (emo)
    {
    case Emotion::HAPPY:
    {
        const FacePreset opts[] = {
            FacePreset::HAPPY_ARCH,
            FacePreset::HAPPY_CHEVRON,
            FacePreset::GRIN_TEETH,
            FacePreset::LOVE_HEART,
            FacePreset::STAR_EYES};
        return opts[rand_range(5)];
    }
    case Emotion::ANGRY:
    {
        const FacePreset opts[] = {
            FacePreset::ANGRY_FURROW,
            FacePreset::ANGRY_GRIT};
        return opts[rand_range(2)];
    }
    case Emotion::UPSET:
    {
        const FacePreset opts[] = {
            FacePreset::UPSET_SAD,
            FacePreset::CRYING_TEARS,
            FacePreset::DIZZY_SPIRAL};
        return opts[rand_range(3)];
    }
    case Emotion::NORMAL:
    default:
    {
        const FacePreset opts[] = {
            FacePreset::NORMAL,
            FacePreset::NORMAL,
            FacePreset::SHY_BLUSH,
            FacePreset::CONFUSED};
        return opts[rand_range(4)];
    }
    }
}
// ================= EMOTION ENGINE (EXACT DIAGRAM GRAPH) =================
void process_interaction(Interaction input)
{
    Emotion prev = current_emotion;
    Emotion next = prev;
    switch (prev)
    {
    case Emotion::NORMAL:
        if (input == Interaction::PET_HEAD)
            next = Emotion::HAPPY;
        else if (input == Interaction::RUB_BACK)
            next = Emotion::ANGRY;
        else if (input == Interaction::RUB_BELLY)
            next = Emotion::ANGRY;
        else if (input == Interaction::HIT_HEAD)
            next = Emotion::UPSET;
        break;
    case Emotion::HAPPY:
        if (input == Interaction::PET_HEAD)
            next = Emotion::NORMAL;
        else if (input == Interaction::RUB_BACK)
            next = Emotion::HAPPY; // Loops in HAPPY
        else if (input == Interaction::RUB_BELLY)
            next = Emotion::HAPPY; // Loops in HAPPY
        else if (input == Interaction::HIT_HEAD)
            next = Emotion::UPSET;
        break;
    case Emotion::ANGRY:
        if (input == Interaction::PET_HEAD)
            next = Emotion::NORMAL;
        else if (input == Interaction::RUB_BACK)
            next = Emotion::ANGRY; // Loops in ANGRY
        else if (input == Interaction::RUB_BELLY)
            next = Emotion::ANGRY; // Loops in ANGRY
        else if (input == Interaction::HIT_HEAD)
            next = Emotion::UPSET;
        break;
    case Emotion::UPSET:
        if (input == Interaction::PET_HEAD)
            next = Emotion::NORMAL;
        else if (input == Interaction::RUB_BACK)
            next = Emotion::ANGRY;
        else if (input == Interaction::RUB_BELLY)
            next = Emotion::ANGRY;
        else if (input == Interaction::HIT_HEAD)
            next = Emotion::UPSET; // Loops in UPSET
        break;
    default:
        next = Emotion::NORMAL;
        break;
    }
    current_emotion = next;
    current_face = pick_preset_for_emotion(next);
    last_interaction_ms = millis();
    if (next == Emotion::HAPPY)
        pending_motion = MotionChoreography::HAPPY_DANCE;
    else if (next == Emotion::ANGRY)
        pending_motion = MotionChoreography::ANGRY_PUFF;
    else if (next == Emotion::UPSET)
        pending_motion = MotionChoreography::UPSET_SLUMP;
    else
        pending_motion = MotionChoreography::CALM_SIGH;
    play_eilik_voice(next);
    ESP_LOGI(TAG, "Emotion Engine: %d -> %d (Face %d)",
             static_cast<int>(prev), static_cast<int>(next), static_cast<int>(current_face));
}
void go_to_startup_state()
{
    robot_running = true;
    current_emotion = Emotion::NORMAL;
    current_face = FacePreset::NORMAL;
    last_interaction_ms = millis();
    pending_motion = MotionChoreography::STARTUP_SEQ;
    play_chirp(440.0f, 660.0f, 90);
    play_chirp(660.0f, 880.0f, 130);
    ESP_LOGI(TAG, ">>> ENTERED STARTUP STATE <<<");
}
// ================= FREERTOS TASKS =================
void oled_task(void *pv)
{
    uint32_t tick = 0;
    int blink_timer = 0;
    while (true)
    {
        tick++;
        if (!robot_running || current_emotion == Emotion::SLEEPING)
        {
            memset(fb, 0, sizeof(fb));
            // Sleeping closed eyes (_ _)
            EilikFaceRenderer::fill_round_rect(fb, 25, 38, 24, 4, 1, true);
            EilikFaceRenderer::fill_round_rect(fb, 79, 38, 24, 4, 1, true);
            // Floating Zzz
            int z = tick % 45;
            if (z > 10)
                EilikFaceRenderer::fill_round_rect(fb, 104, 24, 4, 4, 1, true);
            if (z > 22)
                EilikFaceRenderer::fill_round_rect(fb, 111, 16, 5, 5, 1, true);
            if (z > 34)
                EilikFaceRenderer::fill_round_rect(fb, 118, 8, 6, 6, 1, true);
        }
        else
        {
            blink_timer = (blink_timer + 1) % 95;
            bool is_blinking = (blink_timer > 90);
            int ox = tilt_offset_x + idle_look_x;
            int oy = tilt_offset_y;
            EilikFaceRenderer::render(fb, current_face, ox, oy, is_blinking, tick);
        }
        // Draw 3-second hold progress bar at bottom of screen while GPIO 42 is held
        if (hold_progress_pct > 0)
        {
            int bar_w = (120 * hold_progress_pct) / 100;
            EilikFaceRenderer::fill_round_rect(fb, 4, 59, bar_w, 4, 1, true);
        }
        esp_lcd_panel_draw_bitmap(panel_handle, 0, 0, EilikFaceRenderer::W, EilikFaceRenderer::H, fb);
        vTaskDelay(pdMS_TO_TICKS(33)); // ~30 FPS
    }
}
void servo_task(void *pv)
{
    while (true)
    {
        if (!robot_running)
        {
            vTaskDelay(pdMS_TO_TICKS(50));
            continue;
        }
        MotionChoreography act = pending_motion;
        if (act != MotionChoreography::NONE)
        {
            pending_motion = MotionChoreography::NONE;
            if (act == MotionChoreography::STARTUP_SEQ)
            {
                // Gently center all servos, then perform soft sequential wave
                for (int i = 0; i < NUM_SERVOS; i++)
                    smooth_move(i, 90.0f, 240);
                for (int i = 0; i < NUM_SERVOS; i++)
                    gentle_wave_single(i, 20.0f, 230);
            }
            else if (act == MotionChoreography::HAPPY_DANCE)
            {
                // Cheerful alternating arm flap + subtle head nod
                smooth_move(2, 102.0f, 200);
                smooth_move_dual(0, 118.0f, 1, 62.0f, 240);
                smooth_move_dual(0, 65.0f, 1, 115.0f, 280);
                smooth_move_dual(0, 90.0f, 1, 90.0f, 240);
                smooth_move(2, 90.0f, 200);
            }
            else if (act == MotionChoreography::ANGRY_PUFF)
            {
                // Gentle huff: raise arms slightly + tiny 3-degree micro-shiver (no heavy shaking)
                smooth_move_dual(0, 108.0f, 1, 72.0f, 220);
                for (int k = 0; k < 2; k++)
                {
                    smooth_move_dual(0, 105.0f, 1, 75.0f, 90);
                    smooth_move_dual(0, 111.0f, 1, 69.0f, 90);
                }
                smooth_move_dual(0, 90.0f, 1, 90.0f, 240);
            }
            else if (act == MotionChoreography::UPSET_SLUMP)
            {
                // Slow, droopy head bow + low arms
                smooth_move_dual(0, 72.0f, 1, 108.0f, 380);
                smooth_move(2, 74.0f, 420);
                vTaskDelay(pdMS_TO_TICKS(300));
                smooth_move(2, 90.0f, 380);
                smooth_move_dual(0, 90.0f, 1, 90.0f, 350);
            }
            else if (act == MotionChoreography::CALM_SIGH)
            {
                gentle_wave_single(3, 15.0f, 280);
            }
            else if (act == MotionChoreography::IDLE_GLANCE)
            {
                // Subtle autonomous Eilik look-around
                int dir = (rand_range(2) == 0) ? -1 : 1;
                idle_look_x = dir * 8;
                smooth_move(3, 90.0f + dir * 12.0f, 350);
                vTaskDelay(pdMS_TO_TICKS(450));
                idle_look_x = 0;
                smooth_move(3, 90.0f, 350);
            } else if (act == MotionChoreography::SHOOTING_BURST) {
            // Raise aiming arm (Servo 1) and sweep body (Servo 3) across 3 targets
            const float body_targets[3] = {72.0f, 108.0f, 90.0f};
            smooth_move(1, 130.0f, 180); // Aim arm up

            for (int shot = 0; shot < 3; shot++) {
                smooth_move(3, body_targets[shot], 150); // Turn toward target
                play_laser_shot();                       // Fire blaster sound!
                smooth_move(1, 98.0f, 75);               // Sharp recoil kickback
                smooth_move(1, 130.0f, 120);             // Re-aim
                vTaskDelay(pdMS_TO_TICKS(90));
            }

            // Lower arm and return to current emotion's face
            smooth_move_dual(1, 90.0f, 3, 90.0f, 250);
            current_face = pick_preset_for_emotion(current_emotion);
            }
        }
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}
void sensors_and_control_task(void *pv)
{
    gpio_num_t touches[3] = {TOUCH_HEAD_PIN, TOUCH_BELLY_PIN, TOUCH_BACK_PIN};
    for (int i = 0; i < 3; i++)
    {
        gpio_reset_pin(touches[i]);
        gpio_set_direction(touches[i], GPIO_MODE_INPUT);
        gpio_set_pull_mode(touches[i], GPIO_PULLDOWN_ONLY);
    }
    gpio_reset_pin(BUTTON_PIN);
    gpio_set_direction(BUTTON_PIN, GPIO_MODE_INPUT);
    gpio_set_pull_mode(BUTTON_PIN, GPIO_PULLUP_ONLY);
    bool mpu_ok = init_mpu6050();
    float ax = 0, ay = 0, az = 1.0f;
    int64_t btn_down_ms = 0;
    bool btn_prev = false;
    bool hold_triggered = false;
    while (true)
    {
        int64_t now = millis();
        bool btn_now = (gpio_get_level(BUTTON_PIN) == 0);
        // ===== 1. GPIO 42: 3S HOLD = STARTUP, SHORT CLICK = SHOOTING GUN =====
        if (btn_now && !btn_prev) {
            btn_down_ms = now;
            hold_triggered = false;
        } else if (btn_now && btn_prev) {
            int64_t held_ms = now - btn_down_ms;
            if (!hold_triggered) {
                hold_progress_pct = static_cast<uint8_t>((held_ms * 100) / 3000);
                if (hold_progress_pct > 100) hold_progress_pct = 100;

                if (held_ms >= 3000) {
                    hold_triggered = true;
                    hold_progress_pct = 0;
                    go_to_startup_state();
                }
            }
        } else if (!btn_now && btn_prev) {
            // Released before 3 seconds -> Short click triggers Shooting Gun!
            if (robot_running && !hold_triggered && (now - btn_down_ms > 50)) {
                trigger_shooting_mode();
            }
            hold_progress_pct = 0;
        }
        btn_prev = btn_now;
        // ===== 2. ACTIVE ROBOT INTERACTIONS =====
        if (robot_running)
        {
            if (gpio_get_level(TOUCH_HEAD_PIN) == 1)
            {
                process_interaction(Interaction::PET_HEAD);
                vTaskDelay(pdMS_TO_TICKS(420));
            }
            else if (gpio_get_level(TOUCH_BELLY_PIN) == 1)
            {
                process_interaction(Interaction::RUB_BELLY);
                vTaskDelay(pdMS_TO_TICKS(420));
            }
            else if (gpio_get_level(TOUCH_BACK_PIN) == 1)
            {
                process_interaction(Interaction::RUB_BACK);
                vTaskDelay(pdMS_TO_TICKS(420));
            }
            if (mpu_ok)
            {
                read_mpu6050(ax, ay, az);
                int target_ox = static_cast<int>(ay * 9.0f);
                int target_oy = static_cast<int>(ax * 6.0f);
                tilt_offset_x += (target_ox - tilt_offset_x) / 3;
                tilt_offset_y += (target_oy - tilt_offset_y) / 3;
                // Tap / Hit on Forehead
                float total_g = sqrtf(ax * ax + ay * ay + az * az);
                if (total_g > 1.55f)
                {
                    process_interaction(Interaction::HIT_HEAD);
                    vTaskDelay(pdMS_TO_TICKS(550));
                }
            }
            // Autonomous Eilik idle life every ~7 seconds if untouched
            if ((now - last_interaction_ms > 7000) && pending_motion == MotionChoreography::NONE)
            {
                last_interaction_ms = now;
                if (current_emotion == Emotion::NORMAL)
                {
                    current_face = pick_preset_for_emotion(Emotion::NORMAL);
                }
                pending_motion = MotionChoreography::IDLE_GLANCE;
            }
        }
        vTaskDelay(pdMS_TO_TICKS(25));
    }
}
extern "C" void app_main(void)
{
    init_oled();
    init_servos();
    init_audio();
    xTaskCreate(oled_task, "oled_task", 4096, nullptr, 5, nullptr);
    xTaskCreate(servo_task, "servo_task", 4096, nullptr, 5, nullptr);
    xTaskCreate(sensors_and_control_task, "ctrl_task", 4096, nullptr, 5, nullptr);
}
#endif