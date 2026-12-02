// GPIO41 -> 10 кОм -> BC547B -> IN модуля реле. Контакт реле: COM -> GND, NO -> GPIO21.
#include <Arduino.h>

#define RELAY_PIN   41    // керує реле (HIGH = реле увімкнене)
#define CONTACT_PIN 21    // контакт NO, INPUT_PULLUP: розімкнено = HIGH, замкнено = LOW
#define N           10    // скільки вимірювань
#define QUIET_MS    20    // брязкіт скінчився, якщо 20 мс не було жодного фронту

// Змінні, які змінює переривання. volatile = "може змінитися будь-коли".
volatile unsigned long firstEdge = 0;   // час першого фронту (мкс)
volatile unsigned long lastEdge  = 0;   // час останнього фронту (мкс)
volatile int edges = 0;                 // скільки фронтів (1 = без брязкоту)

// Переривання: викликається на КОЖНИЙ фронт контакту (і вгору, і вниз).
void IRAM_ATTR onContact() {
  unsigned long now = micros();
  if (edges == 0) firstEdge = now;      // перший фронт запам'ятовуємо один раз
  lastEdge = now;                       // останній оновлюємо щоразу
  edges++;
}

// Перемкнути реле і зміряти. Повертає час до першого фронту в мс (або -1, якщо фронтів нема).
float measure(bool on, float &settleMs, int &edgeCount) {
  edges = 0;
  unsigned long t0 = micros();
  digitalWrite(RELAY_PIN, on ? HIGH : LOW);

  // Чекаємо, поки брязкіт скінчиться (QUIET_MS тиші), але не довше 200 мс.
  while (true) {
    unsigned long now = micros();
    if (edges == 0 && now - t0 > 200000UL) break;                  // контакт так і не спрацював
    if (edges > 0 && now - lastEdge > QUIET_MS * 1000UL) break;    // тиша: усе
  }

  edgeCount = edges;
  if (edges == 0) { settleMs = -1; return -1; }
  settleMs = (lastEdge - t0) / 1000.0;
  return (firstEdge - t0) / 1000.0;
}

void setup() {
  Serial.begin(115200);
  delay(1500);
  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, LOW);
  pinMode(CONTACT_PIN, INPUT_PULLUP);
  delay(500);
  attachInterrupt(digitalPinToInterrupt(CONTACT_PIN), onContact, CHANGE);

  Serial.println("\n #  | ON, мс | ON стаб., мс | фронтів || OFF, мс | OFF стаб., мс | фронтів");
  float sumOn = 0, sumOff = 0;
  int ok = 0;

  for (int i = 1; i <= N; i++) {
    float onSettle, offSettle;
    int onEdges, offEdges;
    float tOn = measure(true, onSettle, onEdges);     // вмикаємо
    delay(300);
    float tOff = measure(false, offSettle, offEdges); // вимикаємо
    delay(500);

    Serial.printf("%2d  | %6.3f | %12.3f | %7d || %7.3f | %13.3f | %7d\n",
                  i, tOn, onSettle, onEdges, tOff, offSettle, offEdges);
    if (tOn < 0 || tOff < 0) { Serial.println("    ^ немає сигналу з контакту, перевір дроти NO і COM"); continue; }
    sumOn += tOn; sumOff += tOff; ok++;
  }

  if (ok > 0) {
    Serial.printf("\nСередній час вмикання:  %.3f мс (з %d вимірювань)\n", sumOn / ok, ok);
    Serial.printf("Середній час вимикання: %.3f мс\n", sumOff / ok);
  } else {
    Serial.println("\nЖодного вдалого вимірювання.");
  }
  Serial.println("Натисни RST на платі, щоб повторити.");
}

void loop() {}
