// Fire and Gas Detection System - FIXED for Tinkercad
// Gas Sensor = A0, Temp Sensor (Fire) = A1

const int GAS_SENSOR = A0;
const int TEMP_SENSOR = A1; // Small sensor at bottom = Fire
const int RED_LED = 2;      // Red LED - top one in your video
const int BLUE_LED = 3;    // Green LED - bottom one in your video
const int BUZZER = 4;       // Buzzer

const int GAS_LIMIT = 100;
const int TEMP_LIMIT = 40; // 40°C = Fire

void setup() {
  pinMode(RED_LED, OUTPUT);
  pinMode(BLUE_LED, OUTPUT);
  pinMode(BUZZER, OUTPUT);
  Serial.begin(9600);
}

void loop() {
  int gasValue = analogRead(GAS_SENSOR);

  // Temp sensor to °C
  int tempReading = analogRead(TEMP_SENSOR);
  float voltage = tempReading * 5.0 / 1024.0;
  float temperatureC = (voltage - 0.5) * 100.0;

  Serial.print("Gas: ");
  Serial.print(gasValue);
  Serial.print(" | Temp: ");
  Serial.print(temperatureC);
  Serial.println(" C");

  bool danger = (gasValue > GAS_LIMIT) || (temperatureC > TEMP_LIMIT);

  if (danger) {
    // DANGER
    digitalWrite(BLUE_LED, LOW);
    digitalWrite(RED_LED, HIGH);
    tone(BUZZER, 1000); // BEEP - this is the fix
    delay(300);
    digitalWrite(RED_LED, LOW);
    noTone(BUZZER);
    delay(300);
  } else {
    // SAFE
    digitalWrite(BLUE_LED, HIGH);
    digitalWrite(RED_LED, LOW);
    noTone(BUZZER);
    delay(100);
  }
}
