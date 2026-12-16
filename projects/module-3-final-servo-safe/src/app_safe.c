// Задача 2: сейф. Код набирається енкодером:
//   - клаци в один бік: поточна цифра 0 -> 1 -> ... -> 9 -> 0 (по колу);
//   - перший клац у інший бік (і найперший клац спроби): попередня цифра підтверджена, нова = 0;
//   - коли всі SAFE_PIN_LEN цифр підтверджені (тобто після зміни напрямку за останньою), код перевіряється;
//   - кнопка: скидання набраного = нова спроба (рахується як спроба).
// Відкрито: мелодія, серво на LOCK_OPEN_DEG, реле увімкнене. Кнопка зачиняє.
// Спроби вичерпано: сирена і блокування до перезавантаження.
#include "apps.h"
#include "buzzer.h"
#include "config.h"
#include "encoder.h"
#include "servo.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <esp_log.h>

#define COUNT_OF(a)     (sizeof(a) / sizeof((a)[0]))

static const char *TAG = "safe";

static const uint8_t PIN_CODE[] = SAFE_PIN;
#define SAFE_PIN_LEN    COUNT_OF(PIN_CODE)
_Static_assert(SAFE_PIN_LEN >= 1 && SAFE_PIN_LEN <= 8, "SAFE_PIN: 1..8 digits");

static const note_t MELODY_OPEN[]  = { {523, 120}, {659, 120}, {784, 120}, {1047, 300} };
static const note_t MELODY_WRONG[] = { {330, 200}, {262, 400} };
static const note_t MELODY_ALARM[] = { {880, 150}, {440, 150}, {880, 150}, {440, 150},
                                       {880, 150}, {440, 150}, {880, 150}, {440, 150} };
#define ALARM_REPEATS   3

typedef enum { SAFE_ENTERING, SAFE_OPEN } safe_state_t;

typedef struct {
    safe_state_t state;
    uint8_t entered[SAFE_PIN_LEN];  // підтверджені цифри
    size_t  count;                  // скільки підтверджено
    int     digit;                  // цифра, яку зараз крутять
    int     dir;                    // 0 = ще не почали, +1 / -1 = напрямок поточної цифри
    int     attempts_left;
} safe_t;

static void console_print(const char *text)
{
    fputs(text, stdout);
    fflush(stdout);                 // без '\n' stdout сам не виштовхується
}

static void lock_set(bool open)
{
    servo_set_angle(open ? LOCK_OPEN_DEG : LOCK_CLOSED_DEG);
    gpio_set_level(PIN_RELAY, open ? RELAY_ON_LEVEL : !RELAY_ON_LEVEL);
}

static void lock_init(void)
{
    gpio_reset_pin(PIN_RELAY);
    gpio_set_direction(PIN_RELAY, GPIO_MODE_OUTPUT);
    lock_set(false);
}

static void attempt_start(safe_t *s)
{
    s->count = 0;
    s->digit = 0;
    s->dir = 0;
    ESP_LOGI(TAG, "Attempts left: %d. Dial %u digits, turn back to confirm each one.",
             s->attempts_left, (unsigned)SAFE_PIN_LEN);
    console_print("PIN: ");
}

static void block_forever(void)
{
    ESP_LOGE(TAG, "No attempts left. LOCKED until reset.");
    for (int i = 0; i < ALARM_REPEATS; i++) {
        buzzer_play(MELODY_ALARM, COUNT_OF(MELODY_ALARM));
    }
    while (true) {
        vTaskDelay(portMAX_DELAY);
    }
}

static void attempt_failed(safe_t *s, const char *reason)
{
    s->attempts_left--;
    ESP_LOGW(TAG, "%s", reason);
    if (s->attempts_left <= 0) {
        block_forever();
    }
    buzzer_play(MELODY_WRONG, COUNT_OF(MELODY_WRONG));
    attempt_start(s);
}

static void open_safe(safe_t *s)
{
    s->state = SAFE_OPEN;
    ESP_LOGI(TAG, "OPEN. Press the button to close.");
    lock_set(true);
    buzzer_play(MELODY_OPEN, COUNT_OF(MELODY_OPEN));
}

static void close_safe(safe_t *s)
{
    s->state = SAFE_ENTERING;
    s->attempts_left = SAFE_MAX_ATTEMPTS;
    lock_set(false);
    ESP_LOGI(TAG, "Closed.");
    attempt_start(s);
}

static void check_code(safe_t *s)
{
    console_print("\n");
    if (memcmp(s->entered, PIN_CODE, SAFE_PIN_LEN) == 0) {
        open_safe(s);
    } else {
        attempt_failed(s, "Wrong code.");
    }
}

// Один клац у напрямку dir (+1 / -1). Повертає true, коли набрано всі цифри.
static bool dial_tick(safe_t *s, int dir)
{
    if (dir == s->dir) {                        // той самий напрямок: наступне значення цифри
        s->digit = (s->digit + 1) % 10;
        char buf[4];
        snprintf(buf, sizeof buf, "\b%d", s->digit);
        console_print(buf);
        return false;
    }

    if (s->dir != 0) {                          // зміна напрямку: підтверджуємо попередню цифру
        s->entered[s->count++] = (uint8_t)s->digit;
        if (s->count == SAFE_PIN_LEN) {
            return true;
        }
    }
    s->dir = dir;                               // нова цифра починається з 0
    s->digit = 0;
    console_print("0");
    return false;
}

static void handle_steps(safe_t *s, int steps)
{
    int dir = (steps > 0) ? 1 : -1;
    for (int i = 0; i < abs(steps) && s->state == SAFE_ENTERING; i++) {
        if (dial_tick(s, dir)) {
            check_code(s);
        }
    }
}

static void handle_button(safe_t *s)
{
    if (s->state == SAFE_OPEN) {
        close_safe(s);
    } else {
        console_print("\n");
        attempt_failed(s, "Reset (counts as an attempt).");
    }
}

void app_safe_run(void)
{
    safe_t s = { 0 };
    lock_init();
    close_safe(&s);

    while (true) {
        int steps = encoder_read_steps();
        if (steps != 0) {
            handle_steps(&s, steps);
        }

        btn_event_t ev = encoder_button_poll();
        if (ev == BTN_SHORT || ev == BTN_LONG) {
            handle_button(&s);
        }

        vTaskDelay(pdMS_TO_TICKS(POLL_PERIOD_MS));
    }
}
