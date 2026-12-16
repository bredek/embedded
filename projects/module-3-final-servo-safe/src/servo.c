#include "servo.h"
#include "config.h"
#include "util.h"

#include <inttypes.h>
#include <driver/ledc.h>
#include <esp_log.h>

#define SERVO_TIMER         LEDC_TIMER_0
#define SERVO_CHANNEL       LEDC_CHANNEL_0
#define SERVO_RESOLUTION    LEDC_TIMER_14_BIT
#define SERVO_TICKS         (1u << SERVO_RESOLUTION)    // тіків ШІМ за період 20 мс

static const char *TAG = "servo";

void servo_init(void)
{
    ledc_timer_config_t timer = {
        .speed_mode      = LEDC_LOW_SPEED_MODE,
        .timer_num       = SERVO_TIMER,
        .duty_resolution = SERVO_RESOLUTION,
        .freq_hz         = SERVO_FREQ_HZ,
        .clk_cfg         = LEDC_AUTO_CLK,
    };
    ESP_ERROR_CHECK(ledc_timer_config(&timer));

    ledc_channel_config_t channel = {
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .channel    = SERVO_CHANNEL,
        .timer_sel  = SERVO_TIMER,
        .intr_type  = LEDC_INTR_DISABLE,
        .gpio_num   = PIN_SERVO,
        .duty       = 0,
    };
    ESP_ERROR_CHECK(ledc_channel_config(&channel));
}

static uint32_t pulse_us_to_duty(int pulse_us)
{
    return (uint32_t)((uint64_t)pulse_us * SERVO_TICKS / SERVO_PERIOD_US);
}

void servo_set_angle(int deg)
{
    deg = clamp_int(deg, SERVO_MIN_DEG, SERVO_MAX_DEG);
    int pulse_us = map_range(deg, 0, SERVO_FULL_DEG, SERVO_PULSE_MIN_US, SERVO_PULSE_MAX_US);
    uint32_t duty = pulse_us_to_duty(pulse_us);

    ESP_ERROR_CHECK(ledc_set_duty(LEDC_LOW_SPEED_MODE, SERVO_CHANNEL, duty));
    ESP_ERROR_CHECK(ledc_update_duty(LEDC_LOW_SPEED_MODE, SERVO_CHANNEL));
    ESP_LOGD(TAG, "%d deg -> %d us -> duty %" PRIu32, deg, pulse_us, duty);
}
