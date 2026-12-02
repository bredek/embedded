// Модуль 2.5. Таймери: витяжний вентилятор
// ESP32-S3 N16R8, Arduino Framework + PlatformIO.
//
// Вентилятор вмикається кожні FAN_PERIOD_S секунд на FAN_ON_S секунд.
// Розклад тримають два апаратні таймери esp_timer:
//   periodicTimer: раз на період викликає onPeriod() -> вмикає вентилятор
//                  і запускає oneShotTimer;
//   oneShotTimer:  через FAN_ON_S викликає onOff() -> вимикає вентилятор.
// Колбеки виконує системний таск esp_timer, тому цикл іде сам,
// без delay() і без участі loop(). loop() лише друкує лог і годує watchdog.
//
// Підключення GPIO41 -> 10k -> база BC547B -> IN модуля реле
// (+10k підтяжка IN до 5V). GPIO41 HIGH = реле ON.
// LED_ON / LED_IDLE: світлодіоди через 220..330 Ом на GND.

#include <Arduino.h>
#include <esp_timer.h>
#include <esp_task_wdt.h>

// ---------- Налаштування ----------
#ifndef DEBUG_FAST
#define DEBUG_FAST 1            // 1 = швидкий режим для налагодження
#endif

#if DEBUG_FAST
#define FAN_PERIOD_S  60UL      // "година" = 60 с
#define FAN_ON_S      15UL      // "15 хв"  = 15 с (та сама пропорція 1:4)
#else
#define FAN_PERIOD_S  3600UL    // 1 година
#define FAN_ON_S      900UL     // 15 хвилин
#endif

static_assert(FAN_ON_S < FAN_PERIOD_S, "FAN_ON_S must be shorter than FAN_PERIOD_S");

#define PIN_FAN       41        // реле через BC547B
#define PIN_LED_ON    4         // світиться, коли вентилятор працює
#define PIN_LED_IDLE  5         // світиться, коли вентилятор стоїть
#define WDT_TIMEOUT_S 5         // task watchdog для loop()
#define SAFETY_S      2         // запас для перевірки "вентилятор завис увімкненим"

#define US(s) ((uint64_t)(s) * 1000000ULL)

// ---------- Стан ----------
enum Event : uint8_t { EV_ON, EV_OFF, EV_SKIP };

static esp_timer_handle_t periodicTimer = nullptr;
static esp_timer_handle_t oneShotTimer  = nullptr;
static QueueHandle_t      logQueue      = nullptr;

static volatile bool    fanOn      = false;
static volatile int64_t fanOnSince = 0;   // мкс, esp_timer_get_time()
static volatile uint32_t cycles    = 0;

static void setFan(bool on) {
  digitalWrite(PIN_FAN,      on ? HIGH : LOW);
  digitalWrite(PIN_LED_ON,   on ? HIGH : LOW);
  digitalWrite(PIN_LED_IDLE, on ? LOW  : HIGH);
  fanOn = on;
}

static void logEvent(Event e) {
  // Колбек нічого не друкує сам: лише кладе подію в чергу (без очікування).
  xQueueSend(logQueue, &e, 0);
}

// ---------- Колбеки таймерів (контекст таску esp_timer) ----------
static void onOff(void *) {
  setFan(false);
  logEvent(EV_OFF);
}

static void onPeriod(void *) {
  // Захист від повторного запуску: якщо вже працює, не стартуємо вдруге.
  if (fanOn) {
    logEvent(EV_SKIP);
    return;
  }
  setFan(true);
  fanOnSince = esp_timer_get_time();
  cycles = cycles + 1;
  esp_timer_start_once(oneShotTimer, US(FAN_ON_S));
  logEvent(EV_ON);
}

// ---------- Налаштування ----------
void setup() {
  Serial.begin(115200);

  pinMode(PIN_FAN, OUTPUT);
  pinMode(PIN_LED_ON, OUTPUT);
  pinMode(PIN_LED_IDLE, OUTPUT);
  setFan(false);

  logQueue = xQueueCreate(8, sizeof(Event));

  const esp_timer_create_args_t periodicArgs = {
    .callback = &onPeriod, .arg = nullptr,
    .dispatch_method = ESP_TIMER_TASK, .name = "fan_period"
  };
  const esp_timer_create_args_t oneShotArgs = {
    .callback = &onOff, .arg = nullptr,
    .dispatch_method = ESP_TIMER_TASK, .name = "fan_off"
  };
  ESP_ERROR_CHECK(esp_timer_create(&periodicArgs, &periodicTimer));
  ESP_ERROR_CHECK(esp_timer_create(&oneShotArgs,  &oneShotTimer));

  Serial.printf("\n[fan] period=%lus on=%lus (DEBUG_FAST=%d)\n",
                FAN_PERIOD_S, FAN_ON_S, DEBUG_FAST);

  onPeriod(nullptr);                                        // перший цикл одразу
  ESP_ERROR_CHECK(esp_timer_start_periodic(periodicTimer, US(FAN_PERIOD_S)));

  // Task watchdog: якщо loop() зависне на WDT_TIMEOUT_S, ESP32 перезавантажиться.
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  const esp_task_wdt_config_t wdtCfg = {
    .timeout_ms = WDT_TIMEOUT_S * 1000, .idle_core_mask = 0, .trigger_panic = true
  };
  esp_task_wdt_reconfigure(&wdtCfg);
#else
  esp_task_wdt_init(WDT_TIMEOUT_S, true);
#endif
  esp_task_wdt_add(NULL);
}

// ---------- loop: тільки лог, watchdog і аварійна перевірка ----------
void loop() {
  esp_task_wdt_reset();

  Event e;
  while (xQueueReceive(logQueue, &e, 0) == pdTRUE) {
    uint32_t t = (uint32_t)(esp_timer_get_time() / 1000000);
    switch (e) {
      case EV_ON:   Serial.printf("[%6lus] FAN ON  (cycle %lu)\n", (unsigned long)t, (unsigned long)cycles); break;
      case EV_OFF:  Serial.printf("[%6lus] FAN OFF\n", (unsigned long)t); break;
      case EV_SKIP: Serial.printf("[%6lus] SKIP: fan already ON\n", (unsigned long)t); break;
    }
  }

  // Аварійна перевірка: вентилятор не може працювати довше FAN_ON_S + SAFETY_S.
  if (fanOn && esp_timer_get_time() - fanOnSince > (int64_t)US(FAN_ON_S + SAFETY_S)) {
    esp_timer_stop(oneShotTimer);
    setFan(false);
    Serial.println("[fan] SAFETY: forced OFF");
  }
}
