/*
  Fire or Gas Alert - ESP32 + Blynk
  - Fire or gas detected -> BLUE LED OFF, buzzer beeps, RED LED flashes with the buzzer
  - Nothing detected     -> BLUE LED ON, RED LED OFF, buzzer silent
  - The RED LED always follows the buzzer: ON when the buzzer is ON, OFF when it is OFF
*/

#define BLYNK_TEMPLATE_ID   ""
#define BLYNK_TEMPLATE_NAME ""
#define BLYNK_AUTH_TOKEN    ""

#include <WiFi.h>
#include <BlynkSimpleEsp32.h>

char ssid[] = "";
char pass[] = "";

// ---------- Pins ----------
#define GAS_PIN       34
#define FLAME_PIN     27
#define BUZZER_PIN    18
#define RED_LED_PIN   23     // red LED follows the buzzer
#define BLUE_LED_PIN  26      // blue LED = safe

// ---------- Settings ----------
const unsigned long WARMUP_MS     = 60000;
const int  BASELINE_SAMPLES       = 50;
const int  GAS_MARGIN_PERCENT     = 40;
const int  GAS_MARGIN_MIN         = 200;
const int  CONFIRM_COUNT          = 3;
const int  FLAME_ACTIVE_LEVEL     = HIGH;   // set to the level your sensor gives on flame
const unsigned long NOTIFY_GAP_MS = 60000;

BlynkTimer timer;

int  gasThreshold = 0;
int  gasValue = 0;
int  gasHits = 0;
int  flameHits = 0;

bool flameNow = false;
bool gasAlarm = false;
bool flameAlarm = false;
bool buzzerOn = false;

unsigned long lastBeep = 0;
unsigned long lastGasNotify = 0;
unsigned long lastFireNotify = 0;
unsigned long lastBlynkTry = 0;

// ---------- Buzzer + Red LED (always together) ----------
void setBuzzer(bool on) {
  buzzerOn = on;
  digitalWrite(BUZZER_PIN,  on ? HIGH : LOW);
  digitalWrite(RED_LED_PIN, on ? HIGH : LOW);   // red LED mirrors the buzzer
}

// ---------- Blue LED: on = safe, off = danger ----------
void showDanger() {
  digitalWrite(BLUE_LED_PIN, LOW);
}

void showSafe() {
  digitalWrite(BLUE_LED_PIN, HIGH);
}

// ---------- Read Gas Sensor ----------
int readGas() {
  long sum = 0;
  for (int i = 0; i < 8; i++) {
    sum += analogRead(GAS_PIN);
    delay(2);
  }
  return sum / 8;
}

// ---------- Beep ----------
void beep(int ms) {
  setBuzzer(true);
  delay(ms);
  setBuzzer(false);
}

// ---------- Warmup ----------
void warmUp() {
  unsigned long start = millis();
  while (millis() - start < WARMUP_MS) {
    int left = (WARMUP_MS - (millis() - start)) / 1000;
    Serial.print("Warming up... ");
    Serial.print(left);
    Serial.println(" sec");
    delay(1000);
  }
}

// ---------- Calibration ----------
void calibrate() {
  Serial.println("Calibrating in clean air...");
  long sum = 0;
  for (int i = 0; i < BASELINE_SAMPLES; i++) {
    sum += readGas();
    delay(100);
  }

  int baseline  = sum / BASELINE_SAMPLES;
  int byPercent = baseline + (baseline * GAS_MARGIN_PERCENT) / 100;
  int byMinimum = baseline + GAS_MARGIN_MIN;

  gasThreshold = max(byPercent, byMinimum);
  if (gasThreshold > 4000) gasThreshold = 4000;

  Serial.print("Baseline = ");
  Serial.println(baseline);
  Serial.print("Threshold = ");
  Serial.println(gasThreshold);
}

// ---------- Sensor Checking ----------
void checkSensors() {
  gasValue = readGas();
  flameNow = (digitalRead(FLAME_PIN) == FLAME_ACTIVE_LEVEL);
  bool gasHigh = (gasValue > gasThreshold);

  gasHits   = constrain(gasHits   + (gasHigh  ? 1 : -1), 0, CONFIRM_COUNT);
  flameHits = constrain(flameHits + (flameNow ? 1 : -1), 0, CONFIRM_COUNT);

  if (gasHits   >= CONFIRM_COUNT) gasAlarm   = true;
  if (gasHits   == 0)             gasAlarm   = false;
  if (flameHits >= CONFIRM_COUNT) flameAlarm = true;
  if (flameHits == 0)             flameAlarm = false;

  Serial.print("Gas=");
  Serial.print(gasValue);
  Serial.print(" Threshold=");
  Serial.print(gasThreshold);
  Serial.print(" Flame=");
  Serial.print(flameNow ? "YES" : "NO");
  Serial.print(" WiFi=");
  Serial.print(WiFi.status() == WL_CONNECTED ? "OK" : "OFF");
  Serial.print(" Blynk=");
  Serial.println(Blynk.connected() ? "OK" : "OFF");

  // Notifications
  if (Blynk.connected()) {
    if (gasAlarm && millis() - lastGasNotify >= NOTIFY_GAP_MS) {
      lastGasNotify = millis();
      Blynk.logEvent("gas_alert", "Gas or Smoke Detected!");
    }
    if (flameAlarm && millis() - lastFireNotify >= NOTIFY_GAP_MS) {
      lastFireNotify = millis();
      Blynk.logEvent("fire_alert", "Fire Detected!");
    }
  }
}

// ---------- Blynk Update ----------
void sendToBlynk() {
  if (!Blynk.connected()) return;

  Blynk.virtualWrite(V0, gasValue);
  Blynk.virtualWrite(V1, flameNow ? 1 : 0);

  if (flameAlarm && gasAlarm)  Blynk.virtualWrite(V2, "FIRE + SMOKE");
  else if (flameAlarm)         Blynk.virtualWrite(V2, "FIRE DETECTED");
  else if (gasAlarm)           Blynk.virtualWrite(V2, "GAS/SMOKE DETECTED");
  else                         Blynk.virtualWrite(V2, "SAFE");
}

// ---------- Alarm + LEDs ----------
void updateAlarm() {

  // SAFE: blue ON, buzzer OFF, red OFF
  if (!flameAlarm && !gasAlarm) {
    showSafe();
    setBuzzer(false);
    return;
  }

  // DANGER: blue OFF, buzzer beeps, red flashes with it
  showDanger();

  unsigned long interval = flameAlarm ? 150 : 500;   // flame fast, gas slow

  if (millis() - lastBeep >= interval) {
    lastBeep = millis();
    setBuzzer(!buzzerOn);
  }
}

// ---------- Setup ----------
void setup() {
  Serial.begin(115200);

  pinMode(FLAME_PIN, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(RED_LED_PIN, OUTPUT);
  pinMode(BLUE_LED_PIN, OUTPUT);

  setBuzzer(false);
  showSafe();

  analogReadResolution(12);
  analogSetPinAttenuation(GAS_PIN, ADC_11db);

  Serial.println("Fire/Gas Alert Starting");
  beep(200);

  WiFi.begin(ssid, pass);
  Blynk.config(BLYNK_AUTH_TOKEN);

  warmUp();
  calibrate();

  timer.setInterval(500L, checkSensors);
  timer.setInterval(2000L, sendToBlynk);

  beep(100);
  delay(100);
  beep(100);

  Serial.println("System Ready");
}

// ---------- Loop ----------
void loop() {
  if (WiFi.status() == WL_CONNECTED) {
    if (Blynk.connected()) {
      Blynk.run();
    } else if (millis() - lastBlynkTry > 10000) {
      lastBlynkTry = millis();
      Blynk.connect(3000);
    }
  }

  timer.run();
  updateAlarm();
}