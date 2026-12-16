// Усі піни й налаштування в одному місці. ESP32-S3 DevKitC-1 N16R8.
// Не використовуємо GPIO 26-37 (flash + octal PSRAM) і 19/20 (USB).
#pragma once

#include <driver/gpio.h>

// ---------- Піни ----------
#define PIN_SERVO           GPIO_NUM_14     // SG90, сигнал (оранжевий дріт)
#define PIN_LDR             GPIO_NUM_9      // = ADC1_CH8, вузол дільника LDR
#define PIN_ENC_A           GPIO_NUM_15     // KY-040 CLK (якщо напрямок навпаки, поміняй A і B)
#define PIN_ENC_B           GPIO_NUM_16     // KY-040 DT
#define PIN_ENC_BTN         GPIO_NUM_17     // KY-040 SW (кнопка на GND)
#define PIN_BUZZER          GPIO_NUM_18     // KY-006 S (пасивний зумер)
#define PIN_RELAY           GPIO_NUM_41     // реле через BC547B, як у lab-12

// ---------- Сервопривід ----------
#define SERVO_FREQ_HZ       50
#define SERVO_PERIOD_US     (1000000 / SERVO_FREQ_HZ)
#define SERVO_PULSE_MIN_US  500             // імпульс для 0 град
#define SERVO_PULSE_MAX_US  2500            // імпульс для 180 град
#define SERVO_FULL_DEG      180
#define SERVO_MIN_DEG       10              // безпечні межі валу
#define SERVO_MAX_DEG       170
#define SERVO_CENTER_DEG    90

// ---------- Енкодер і кнопка ----------
#define ENC_PULSES_PER_DETENT   4           // KY-040: 4 фронти на клац (у деяких 2)
#define ENC_GLITCH_NS           1000        // апаратний фільтр PCNT
#define BTN_DEBOUNCE_MS         30
#define BTN_LONG_PRESS_MS       800
#define POLL_PERIOD_MS          10          // = 1 тік FreeRTOS при 100 Гц

// ---------- Задача 1: серво енкодером ----------
#define STEP_COARSE_DEG     10              // кут на один клац
#define STEP_FINE_DEG       (STEP_COARSE_DEG / 2)
#define BEEP_LIMIT_HZ       2000
#define BEEP_LIMIT_MS       60

// ---------- Задача 2: сейф ----------
#define SAFE_PIN            { 1, 2, 3, 4 }  // код, до 8 цифр
#define SAFE_MAX_ATTEMPTS   3               // скидання кнопкою теж спроба
#define LOCK_CLOSED_DEG     SERVO_MIN_DEG
#define LOCK_OPEN_DEG       100
#define RELAY_ON_LEVEL      1               // через BC547B: 1 = реле увімкнене

// ---------- Вихідна задача: LDR -> серво ----------
#define LIGHT_MIN_MV        50
#define LIGHT_MAX_MV        3000
#define LDR_PERIOD_MS       100
