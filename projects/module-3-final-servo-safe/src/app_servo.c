// Задача 1: клац енкодера = крок кута. Кнопка: крок / 2 і назад. Довге утримання: центр.
#include "apps.h"
#include "buzzer.h"
#include "config.h"
#include "encoder.h"
#include "servo.h"
#include "util.h"

#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <esp_log.h>

static const char *TAG = "servo-app";

typedef struct {
    int angle_deg;
    int step_deg;
} servo_ctl_t;

static void move_to(servo_ctl_t *s, int deg)
{
    s->angle_deg = deg;
    servo_set_angle(deg);
    ESP_LOGI(TAG, "angle %3d deg (step %d)", s->angle_deg, s->step_deg);
}

static void turn(servo_ctl_t *s, int steps)
{
    int target = clamp_int(s->angle_deg + steps * s->step_deg, SERVO_MIN_DEG, SERVO_MAX_DEG);

    if (target == s->angle_deg) {       // уже на краю і крутять далі
        ESP_LOGW(TAG, "limit %d deg", s->angle_deg);
        buzzer_tone(BEEP_LIMIT_HZ, BEEP_LIMIT_MS);
        return;
    }
    move_to(s, target);
}

static void toggle_precision(servo_ctl_t *s)
{
    s->step_deg = (s->step_deg == STEP_COARSE_DEG) ? STEP_FINE_DEG : STEP_COARSE_DEG;
    ESP_LOGI(TAG, "step %d deg", s->step_deg);
}

void app_servo_run(void)
{
    servo_ctl_t s = { .step_deg = STEP_COARSE_DEG };
    move_to(&s, SERVO_CENTER_DEG);

    while (true) {
        int steps = encoder_read_steps();
        if (steps != 0) {
            turn(&s, steps);
        }

        switch (encoder_button_poll()) {
        case BTN_SHORT: toggle_precision(&s);          break;
        case BTN_LONG:  move_to(&s, SERVO_CENTER_DEG); break;
        default:                                       break;
        }

        vTaskDelay(pdMS_TO_TICKS(POLL_PERIOD_MS));
    }
}
