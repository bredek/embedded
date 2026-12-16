// Енкодер через апаратний лічильник PCNT (квадратурне декодування x4, фільтр брязкоту),
// кнопка через опитування з дебаунсом за часом.
#include "encoder.h"
#include "config.h"

#include <stdbool.h>
#include <stdint.h>
#include <driver/pulse_cnt.h>
#include <esp_timer.h>

#define PCNT_LIMIT  1000        // лічильник накопичується далі (accum_count)

typedef struct {
    bool    raw_last;           // останній сирий рівень (true = натиснута)
    bool    pressed;            // стабільний стан після дебаунсу
    bool    long_sent;
    int64_t changed_ms;         // коли сирий рівень змінився востаннє
    int64_t pressed_ms;         // коли стабільно натиснули
} button_t;

static pcnt_unit_handle_t s_unit;
static int s_consumed;          // фронти, які вже віддали як клаци
static button_t s_btn;

static void pcnt_add_channel(gpio_num_t edge_pin, gpio_num_t level_pin,
                             pcnt_channel_edge_action_t rise, pcnt_channel_edge_action_t fall)
{
    pcnt_chan_config_t cfg = { .edge_gpio_num = edge_pin, .level_gpio_num = level_pin };
    pcnt_channel_handle_t ch;
    ESP_ERROR_CHECK(pcnt_new_channel(s_unit, &cfg, &ch));
    ESP_ERROR_CHECK(pcnt_channel_set_edge_action(ch, rise, fall));
    ESP_ERROR_CHECK(pcnt_channel_set_level_action(ch, PCNT_CHANNEL_LEVEL_ACTION_KEEP,
                                                  PCNT_CHANNEL_LEVEL_ACTION_INVERSE));
}

static void encoder_pcnt_init(void)
{
    pcnt_unit_config_t unit_cfg = {
        .low_limit  = -PCNT_LIMIT,
        .high_limit = PCNT_LIMIT,
        .flags.accum_count = true,
    };
    ESP_ERROR_CHECK(pcnt_new_unit(&unit_cfg, &s_unit));

    pcnt_glitch_filter_config_t filter = { .max_glitch_ns = ENC_GLITCH_NS };
    ESP_ERROR_CHECK(pcnt_unit_set_glitch_filter(s_unit, &filter));

    pcnt_add_channel(PIN_ENC_A, PIN_ENC_B, PCNT_CHANNEL_EDGE_ACTION_DECREASE, PCNT_CHANNEL_EDGE_ACTION_INCREASE);
    pcnt_add_channel(PIN_ENC_B, PIN_ENC_A, PCNT_CHANNEL_EDGE_ACTION_INCREASE, PCNT_CHANNEL_EDGE_ACTION_DECREASE);

    ESP_ERROR_CHECK(pcnt_unit_add_watch_point(s_unit, -PCNT_LIMIT));    // потрібні для accum_count
    ESP_ERROR_CHECK(pcnt_unit_add_watch_point(s_unit, PCNT_LIMIT));
    ESP_ERROR_CHECK(pcnt_unit_enable(s_unit));
    ESP_ERROR_CHECK(pcnt_unit_clear_count(s_unit));
    ESP_ERROR_CHECK(pcnt_unit_start(s_unit));

    gpio_pullup_en(PIN_ENC_A);      // KY-040 має свої 10k, але й голий енкодер запрацює
    gpio_pullup_en(PIN_ENC_B);
}

static void encoder_button_init(void)
{
    gpio_config_t cfg = {
        .pin_bit_mask = 1ULL << PIN_ENC_BTN,
        .mode         = GPIO_MODE_INPUT,
        .pull_up_en   = GPIO_PULLUP_ENABLE,     // на KY-040 підтяжки SW часто немає
    };
    ESP_ERROR_CHECK(gpio_config(&cfg));
}

void encoder_init(void)
{
    encoder_pcnt_init();
    encoder_button_init();
}

int encoder_read_steps(void)
{
    int count = 0;
    ESP_ERROR_CHECK(pcnt_unit_get_count(s_unit, &count));
    int steps = (count - s_consumed) / ENC_PULSES_PER_DETENT;
    s_consumed += steps * ENC_PULSES_PER_DETENT;
    return steps;
}

btn_event_t encoder_button_poll(void)
{
    int64_t now_ms = esp_timer_get_time() / 1000;
    bool raw = gpio_get_level(PIN_ENC_BTN) == 0;        // натиснута = LOW

    if (raw != s_btn.raw_last) {                        // рівень змінився: чекаємо, поки заспокоїться
        s_btn.raw_last = raw;
        s_btn.changed_ms = now_ms;
        return BTN_NONE;
    }
    if (now_ms - s_btn.changed_ms < BTN_DEBOUNCE_MS) {
        return BTN_NONE;
    }

    if (raw != s_btn.pressed) {                         // стабільна зміна стану
        s_btn.pressed = raw;
        if (raw) {
            s_btn.pressed_ms = now_ms;
            s_btn.long_sent = false;
            return BTN_NONE;
        }
        return s_btn.long_sent ? BTN_NONE : BTN_SHORT;  // відпустили
    }

    if (s_btn.pressed && !s_btn.long_sent && now_ms - s_btn.pressed_ms >= BTN_LONG_PRESS_MS) {
        s_btn.long_sent = true;
        return BTN_LONG;
    }
    return BTN_NONE;
}
