// Вихідна задача після рефакторингу: світло на LDR -> кут сервоприводу.
#include "apps.h"
#include "config.h"
#include "ldr.h"
#include "servo.h"
#include "util.h"

#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <esp_log.h>

static const char *TAG = "ldr";

static int light_mv_to_deg(int mv)
{
    return map_range(mv, LIGHT_MIN_MV, LIGHT_MAX_MV, SERVO_MIN_DEG, SERVO_MAX_DEG);
}

void app_ldr_run(void)
{
    int last_deg = -1;

    while (true) {
        int mv = ldr_read_mv();
        int deg = light_mv_to_deg(mv);

        if (deg != last_deg) {          // лог лише коли кут змінився, а не кожні 100 мс
            servo_set_angle(deg);
            ESP_LOGI(TAG, "%4d mV -> %3d deg", mv, deg);
            last_deg = deg;
        }
        vTaskDelay(pdMS_TO_TICKS(LDR_PERIOD_MS));
    }
}
