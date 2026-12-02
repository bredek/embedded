// Світлофор за ПДР України (ESP32-S3, Arduino Framework)
//
// Цикл: ЗЕЛЕНИЙ -> ЗЕЛЕНИЙ МИГОТЛИВИЙ -> ЖОВТИЙ -> ЧЕРВОНИЙ -> ЧЕРВОНИЙ+ЖОВТИЙ -> ЗЕЛЕНИЙ ...
// Особливий режим: ЖОВТИЙ МИГОТЛИВИЙ (нерегульоване перехрестя / перехід).
//
// Підключення:
//   GPIO4 -> 220 Ом -> LED червоний -> GND
//   GPIO5 -> 220 Ом -> LED жовтий   -> GND
//   GPIO6 -> 220 Ом -> LED зелений  -> GND
//   GPIO16 -> кнопка -> GND (внутрішня підтяжка INPUT_PULLUP)
//
// Перемикання режиму "жовтий миготливий": натиснути кнопку АБО надіслати 'y' у Serial.
// Повторне натискання / 'y' повертає звичайний цикл (починається з червоного).
// Без delay(): усе на millis().

#include <Arduino.h>

// ---------- Піни ----------
#define PIN_RED     4
#define PIN_YELLOW  5
#define PIN_GREEN   6
#define PIN_BUTTON  16

// ---------- Тривалості, мс ----------
#define T_GREEN          10000UL  // зелений
#define T_BLINK_HALF       500UL  // пів періоду миготіння (500 вкл / 500 викл = 1 Гц)
#define GREEN_BLINKS         3    // скільки разів мигне зелений (3 x 1 с = 3 с)
#define T_YELLOW          3000UL  // жовтий
#define T_RED            10000UL  // червоний
#define T_RED_YELLOW      2000UL  // червоний + жовтий
#define T_DEBOUNCE          50UL  // антибрязкіт кнопки

// ---------- Стани ----------
enum State {
  GREEN,
  GREEN_BLINK,
  YELLOW,
  RED,
  RED_YELLOW,
  YELLOW_BLINK   // особливий режим
};

const char *stateName(State s) {
  switch (s) {
    case GREEN:        return "GREEN";
    case GREEN_BLINK:  return "GREEN_BLINK";
    case YELLOW:       return "YELLOW";
    case RED:          return "RED";
    case RED_YELLOW:   return "RED_YELLOW";
    case YELLOW_BLINK: return "YELLOW_BLINK";
  }
  return "?";
}

State state = RED;
uint32_t stateStart = 0;   // коли увійшли в поточний стан

// ---------- Допоміжне ----------
void setLights(bool r, bool y, bool g) {
  digitalWrite(PIN_RED,    r ? HIGH : LOW);
  digitalWrite(PIN_YELLOW, y ? HIGH : LOW);
  digitalWrite(PIN_GREEN,  g ? HIGH : LOW);
}

void enterState(State s, uint32_t now) {
  Serial.printf("[%8lu ms] %s -> %s\n", (unsigned long)now, stateName(state), stateName(s));
  state = s;
  stateStart = now;
}

// true, якщо кнопку щойно натиснули (з антибрязкотом по часу)
bool buttonPressed(uint32_t now) {
  static int stable = HIGH;       // стабільний рівень
  static int lastRaw = HIGH;      // останній сирий рівень
  static uint32_t lastChange = 0;

  int raw = digitalRead(PIN_BUTTON);
  if (raw != lastRaw) {           // рівень змінився -> чекаємо, поки вляжеться
    lastRaw = raw;
    lastChange = now;
  }
  if (now - lastChange >= T_DEBOUNCE && raw != stable) {
    stable = raw;
    if (stable == LOW) return true;   // фронт натискання (до GND)
  }
  return false;
}

bool serialToggle() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == 'y' || c == 'Y') return true;
  }
  return false;
}

// ---------- Arduino ----------
void setup() {
  Serial.begin(115200);
  pinMode(PIN_RED, OUTPUT);
  pinMode(PIN_YELLOW, OUTPUT);
  pinMode(PIN_GREEN, OUTPUT);
  pinMode(PIN_BUTTON, INPUT_PULLUP);
  Serial.println("Traffic light (PDR Ukraine). Button GPIO16 or 'y' = yellow blink on/off");
  stateStart = millis();
  Serial.printf("[%8lu ms] start: %s\n", (unsigned long)stateStart, stateName(state));
}

void loop() {
  uint32_t now = millis();

  // 1) Перемикання особливого режиму
  if (buttonPressed(now) | serialToggle()) {  // '|' щоб викликались обидві функції
    if (state == YELLOW_BLINK) enterState(RED, now);  // назад у цикл, безпечно з червоного
    else                       enterState(YELLOW_BLINK, now);
  }

  // 2) Переходи за часом
  uint32_t t = now - stateStart;              // скільки часу в поточному стані
  switch (state) {
    case GREEN:       if (t >= T_GREEN)                         enterState(GREEN_BLINK, now); break;
    case GREEN_BLINK: if (t >= GREEN_BLINKS * 2 * T_BLINK_HALF) enterState(YELLOW, now);      break;
    case YELLOW:      if (t >= T_YELLOW)                        enterState(RED, now);         break;
    case RED:         if (t >= T_RED)                           enterState(RED_YELLOW, now);  break;
    case RED_YELLOW:  if (t >= T_RED_YELLOW)                    enterState(GREEN, now);       break;
    case YELLOW_BLINK: break;                 // миготить, поки режим не вимкнуть
  }

  // 3) Вихід: лампи за поточним станом
  t = now - stateStart;
  bool blinkOn = (t / T_BLINK_HALF) % 2 == 0; // фаза миготіння: вкл, викл, вкл...
  switch (state) {
    case GREEN:        setLights(false, false, true);    break;
    case GREEN_BLINK:  setLights(false, false, blinkOn); break;
    case YELLOW:       setLights(false, true,  false);   break;
    case RED:          setLights(true,  false, false);   break;
    case RED_YELLOW:   setLights(true,  true,  false);   break;
    case YELLOW_BLINK: setLights(false, blinkOn, false); break;
  }
}
