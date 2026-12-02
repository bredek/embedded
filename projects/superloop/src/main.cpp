// Домашка: три LED блимають незалежно в одному loop(), без delay() і без while().
// Плата: ESP32-S3 DevKitC-1 (N16R8).
// Схема: GPIO4 / GPIO5 / GPIO6 -> резистор 220 Ом -> LED (довга ніжка) -> LED (коротка) -> GND.
//
// "Блимає кожні N мс" тут = стан LED перемикається кожні N мс (півперіод N, повний період 2*N).
#include <Arduino.h>

struct Blinker {
  uint8_t       pin;
  uint32_t      interval;   // мс між перемиканнями
  bool          state;      // поточний стан LED
  uint32_t      lastToggle; // millis() останнього перемикання
};

Blinker leds[] = {
  {4,  200,  false, 0},
  {5,  500,  false, 0},
  {6,  1000, false, 0},
};
const size_t LED_COUNT = sizeof(leds) / sizeof(leds[0]);

void setup() {
  for (size_t i = 0; i < LED_COUNT; i++) {
    pinMode(leds[i].pin, OUTPUT);
    digitalWrite(leds[i].pin, LOW);
    leds[i].lastToggle = millis();
  }
}

void loop() {
  uint32_t now = millis();
  for (size_t i = 0; i < LED_COUNT; i++) {
    if (now - leds[i].lastToggle >= leds[i].interval) {
      leds[i].lastToggle += leds[i].interval;  // без накопичення похибки
      leds[i].state = !leds[i].state;
      digitalWrite(leds[i].pin, leds[i].state ? HIGH : LOW);
    }
  }
}
