// Модуль 3.1. Проста ковзна середня (SMA): LDR + LED з гістерезисом. ESP32-S3.
// Схема: 3V3 - LDR - GPIO4 - 10k - GND.  GPIO5 - 220 Ом - LED - GND.
// LDR зверху: світло -> ADC більше, темно -> ADC менше.
// (Якщо LDR знизу, поміняй знаки порівняння в loop() місцями.)

#include <Arduino.h>
#include <esp_adc/adc_oneshot.h>

const int LED_PIN = 5;
const int N = 16;                 // вибірок у SMA (16 x 20 мс = 0.32 с)
const int ON_THRESHOLD  = 1200;   // темніше за це -> LED ON   (підбери за своїми даними)
const int OFF_THRESHOLD = 1600;   // світліше за це -> LED OFF

adc_oneshot_unit_handle_t adc;
int buf[N];                       // кільцевий буфер
int idx = 0;
long sum = 0;
bool ledOn = false;

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);

  adc_oneshot_unit_init_cfg_t unitCfg = {};
  unitCfg.unit_id = ADC_UNIT_1;
  adc_oneshot_new_unit(&unitCfg, &adc);

  adc_oneshot_chan_cfg_t chCfg = {};
  chCfg.atten = ADC_ATTEN_DB_12;
  chCfg.bitwidth = ADC_BITWIDTH_DEFAULT;
  adc_oneshot_config_channel(adc, ADC_CHANNEL_3, &chCfg);   // GPIO4 = ADC1_CH3

  int first;                      // заповнюємо буфер першою вибіркою,
  adc_oneshot_read(adc, ADC_CHANNEL_3, &first);   // щоб на старті SMA не була 0
  for (int i = 0; i < N; i++) buf[i] = first;
  sum = (long)first * N;
}

void loop() {
  int raw;
  adc_oneshot_read(adc, ADC_CHANNEL_3, &raw);

  sum -= buf[idx];                // прибрали найстарішу вибірку
  buf[idx] = raw;                 // записали нову
  sum += raw;
  idx = (idx + 1) % N;
  int sma = sum / N;

  if (!ledOn && sma < ON_THRESHOLD)  ledOn = true;    // стало темно
  if (ledOn  && sma > OFF_THRESHOLD) ledOn = false;   // стало світло
  digitalWrite(LED_PIN, ledOn);

  Serial.printf("raw:%d,sma:%d,led:%d\n", raw, sma, ledOn ? 4095 : 0);
  delay(20);
}
