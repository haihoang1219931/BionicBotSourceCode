#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/ledc.h"
#include "esp_err.h"

// Servo GPIO pins
#define NUM_SERVOS      4
static const int servo_pins[NUM_SERVOS] = {11, 12, 13, 14};

// LEDC PWM Configuration (50Hz, 14-bit resolution)
#define LEDC_TIMER      LEDC_TIMER_0
#define LEDC_MODE       LEDC_LOW_SPEED_MODE
#define LEDC_DUTY_RES   LEDC_TIMER_14_BIT // 0 to 16383
#define LEDC_FREQUENCY  50                // 50Hz = 20ms period

// Standard Servo Pulse Widths (in microseconds)
// Note: Adjust to 1000us - 2000us if your servos hit mechanical stops
#define SERVO_MIN_US    500
#define SERVO_MAX_US    2500
#define SERVO_MAX_DEG   180

static uint32_t angle_to_duty(float angle) {
    if (angle < 0.0f) angle = 0.0f;
    if (angle > SERVO_MAX_DEG) angle = SERVO_MAX_DEG;

    // Map angle to pulse width (us)
    float pulse_us = SERVO_MIN_US + (angle / SERVO_MAX_DEG) * (SERVO_MAX_US - SERVO_MIN_US);

    // Convert pulse width to 14-bit duty cycle (20,000us period at 50Hz)
    uint32_t max_duty = (1 << LEDC_DUTY_RES) - 1;
    return (uint32_t)((pulse_us / 20000.0f) * max_duty);
}

void servos_init(void) {
    // 1. Configure shared 50Hz timer (zero-initialized with = {})
    ledc_timer_config_t timer_conf = {};
    timer_conf.speed_mode       = LEDC_MODE;
    timer_conf.duty_resolution  = LEDC_DUTY_RES;
    timer_conf.timer_num        = LEDC_TIMER;
    timer_conf.freq_hz          = LEDC_FREQUENCY;
    timer_conf.clk_cfg          = LEDC_AUTO_CLK;
    ESP_ERROR_CHECK(ledc_timer_config(&timer_conf));

    // 2. Configure 4 independent PWM channels (zero-initialized with = {})
    for (int i = 0; i < NUM_SERVOS; i++) {
        ledc_channel_config_t ch_conf = {};
        ch_conf.speed_mode     = LEDC_MODE;
        ch_conf.channel        = (ledc_channel_t)i;
        ch_conf.timer_sel      = LEDC_TIMER;
        ch_conf.intr_type      = LEDC_INTR_DISABLE;
        ch_conf.gpio_num       = servo_pins[i];
        ch_conf.duty           = angle_to_duty(90.0f); // Start at center (90 deg)
        ch_conf.hpoint         = 0;
        ESP_ERROR_CHECK(ledc_channel_config(&ch_conf));
    }
}


void set_servo_angle(int servo_index, float angle) {
    if (servo_index < 0 || servo_index >= NUM_SERVOS) return;

    uint32_t duty = angle_to_duty(angle);
    ESP_ERROR_CHECK(ledc_set_duty(LEDC_MODE, (ledc_channel_t)servo_index, duty));
    ESP_ERROR_CHECK(ledc_update_duty(LEDC_MODE, (ledc_channel_t)servo_index));
}

extern "C" void app_main(void) {
    servos_init();
    printf("Servos initialized to 90 degrees.\n");
    vTaskDelay(pdMS_TO_TICKS(1000));

    while (1) {
        // Move all 4 servos to 0 degrees
        for (int i = 0; i < NUM_SERVOS; i++) {
            set_servo_angle(i, 0.0f);
        }
        vTaskDelay(pdMS_TO_TICKS(1000));

        // Move all 4 servos to 90 degrees
        for (int i = 0; i < NUM_SERVOS; i++) {
            set_servo_angle(i, 90.0f);
        }
        vTaskDelay(pdMS_TO_TICKS(1000));

        // Move all 4 servos to 180 degrees
        for (int i = 0; i < NUM_SERVOS; i++) {
            set_servo_angle(i, 180.0f);
        }
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
