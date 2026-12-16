// Мініпроєкт: сервопривід, енкодер, сейф. ESP32-S3, ESP-IDF.
#include "apps.h"
#include "buzzer.h"
#include "encoder.h"
#include "ldr.h"
#include "servo.h"

void app_main(void)
{
    servo_init();

#if defined(APP_LDR)
    ldr_init();
    app_ldr_run();
#elif defined(APP_SERVO)
    encoder_init();
    buzzer_init();
    app_servo_run();
#elif defined(APP_SAFE)
    encoder_init();
    buzzer_init();
    app_safe_run();
#else
#error "Обери env у platformio.ini: ldr, servo або safe"
#endif
}
