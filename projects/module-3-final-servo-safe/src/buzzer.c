#include "buzzer.h"
#include "config.h"

#include <driver/ledc.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#define BUZZER_TIMER        LEDC_TIMER_1
#define BUZZER_CHANNEL      LEDC_CHANNEL_1
#define BUZZER_RESOLUTION   LEDC_TIMER_10_BIT
#define BUZZER_DUTY_HALF    (1u << (BUZZER_RESOLUTION - 1))     // 50 % = гучніше
#define BUZZER_INIT_HZ      1000
#define NOTE_GAP_MS         20

void buzzer_init(void)
{
    ledc_timer_config_t timer = {
        .speed_mode      = LEDC_LOW_SPEED_MODE,
        .timer_num       = BUZZER_TIMER,
        .duty_resolution = BUZZER_RESOLUTION,
        .freq_hz         = BUZZER_INIT_HZ,
        .clk_cfg         = LEDC_AUTO_CLK,
    };
    ESP_ERROR_CHECK(ledc_timer_config(&timer));

    ledc_channel_config_t channel = {
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .channel    = BUZZER_CHANNEL,
        .timer_sel  = BUZZER_TIMER,
        .intr_type  = LEDC_INTR_DISABLE,
        .gpio_num   = PIN_BUZZER,
        .duty       = 0,                // тиша
    };
    ESP_ERROR_CHECK(ledc_channel_config(&channel));
}

static void buzzer_set_duty(uint32_t duty)
{
    ESP_ERROR_CHECK(ledc_set_duty(LEDC_LOW_SPEED_MODE, BUZZER_CHANNEL, duty));
    ESP_ERROR_CHECK(ledc_update_duty(LEDC_LOW_SPEED_MODE, BUZZER_CHANNEL));
}

void buzzer_tone(int freq_hz, int ms)
{
    if (freq_hz > 0) {
        ESP_ERROR_CHECK(ledc_set_freq(LEDC_LOW_SPEED_MODE, BUZZER_TIMER, freq_hz));
        buzzer_set_duty(BUZZER_DUTY_HALF);
    }
    vTaskDelay(pdMS_TO_TICKS(ms));
    buzzer_set_duty(0);
}

void buzzer_play(const note_t *notes, size_t count)
{
    for (size_t i = 0; i < count; i++) {
        buzzer_tone(notes[i].freq_hz, notes[i].ms);
        vTaskDelay(pdMS_TO_TICKS(NOTE_GAP_MS));
    }
}
