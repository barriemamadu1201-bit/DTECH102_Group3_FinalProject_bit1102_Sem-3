# ESP32 Fire and Gas Detection System with Alarm and Blynk Alerts

A low-cost IoT early-warning device that detects flame and smoke or combustible gas, sounds a local alarm, and sends an alert to the owner's phone over the internet.

**Group 3 project** for *Fundamentals of Computer Systems and Internet of Things*, Faculty of Information and Communication Technology, Limkokwing University of Creative Technology, Sierra Leone (Semester 3, 2026/2027). Lecturer: Mr. Cornelius C. M. Grant.

## Project description

In many homes, schools, shops and markets in Sierra Leone, a fire or gas leak is noticed only after it has spread, because nothing warns people early. Commercial detectors are expensive, and most cannot tell the owner when they are away from the building.

This project builds an affordable device around an ESP32 microcontroller. A flame sensor and an MQ-2 gas and smoke sensor feed the ESP32. When danger is detected, the device:

- sounds a buzzer (fast beeps for flame, slow beeps for gas or smoke),
- flashes a red LED in time with the buzzer and switches off the blue "safe" LED,
- sends a push notification and live readings to the owner's phone through the Blynk IoT platform.

The local alarm keeps working even when WiFi or the internet is down.

**Who it is for:** households, small shops and market traders who cook or work with gas, charcoal or open flames and want an affordable warning, including when they are away.

**Why IoT fits:** the danger happens in one place, but the person who must react may be somewhere else. Only a connected device can warn them in time.

## Features

- Flame detection with an infrared flame sensor
- Smoke and gas detection with an MQ-2 sensor
- Automatic clean-air calibration at every start, so no manual threshold tuning
- Confirmation filter: a reading must be dangerous 3 times in a row to start an alarm, and safe 3 times in a row to clear it, which avoids false alarms
- Different buzzer patterns for flame and gas
- Red and blue LED status indicators
- Phone alerts (`fire_alert`, `gas_alert`) and a live dashboard (gas value, flame state, status text) in Blynk
- Offline-safe: local alarm needs no network, and Blynk reconnects automatically

## How it works

1. **Warm-up:** the MQ-2 heater warms for 60 seconds.
2. **Calibration:** 50 clean-air readings are averaged into a baseline. The alarm threshold is the larger of baseline + 40 percent or baseline + 200 counts (capped at 4000).
3. **Monitoring:** both sensors are read every 0.5 seconds (gas is an average of 8 samples).
4. **Confirmation:** 3 consecutive dangerous readings start an alarm.
5. **Alarm:** buzzer and red LED toggle together (150 ms for flame, 500 ms for gas); blue LED turns off.
6. **Remote alert:** a Blynk event is sent, at most once per minute per event, and the dashboard updates every 2 seconds.

| Condition | Buzzer | Red LED | Blue LED |
|---|---|---|---|
| Safe | Off | Off | On |
| Gas or smoke detected | Slow beeps | Flashes with buzzer | Off |
| Flame detected | Fast beeps | Flashes with buzzer | Off |
| Flame and gas | Fast beeps | Flashes with buzzer | Off |

## Hardware

| Component | Qty | Purpose |
|---|---|---|
| ESP32 DevKit (WROOM-DA) | 1 | Controller with WiFi |
| MQ-2 gas and smoke sensor module | 1 | Smoke and gas |
| Infrared flame sensor module | 1 | Flame |
| Active buzzer | 1 | Audible alarm |
| Red LED and blue LED | 1 each | Status |
| 10k ohm resistors | 3 | Voltage divider on the gas sensor output |
| 220 to 330 ohm resistors | 2 | LED current limiting (recommended, see Safety) |
| Breadboard, jumper wires, USB cable | - | Assembly and power |

## Wiring

| Part | Part pin | ESP32 pin | Notes |
|---|---|---|---|
| MQ-2 | VCC | VIN (5V) | Heater needs 5V |
| MQ-2 | GND | GND | |
| MQ-2 | AO | D34 | Through the voltage divider |
| MQ-2 | DO | not connected | |
| Flame sensor | + | 3V3 | |
| Flame sensor | G | GND | |
| Flame sensor | DO | D27 | |
| Active buzzer | + | D18 | |
| Active buzzer | - | GND | |
| Red LED | long leg | D23 | short leg to GND |
| Blue LED | long leg | D26 | short leg to GND |

**Voltage divider (important):** the MQ-2 runs on 5V, so AO can reach about 5V, but ESP32 pins accept only 3.3V. Connect AO to a 10k resistor to the D34 point, then from D34 to GND through 20k (two 10k resistors in series). The ESP32 sees two thirds of the sensor voltage. D34 is an ADC1 pin, so it keeps working while WiFi is on.

## Software setup

1. Install the **Arduino IDE** and the **ESP32 board package** (Boards Manager, "esp32" by Espressif).
2. Install the **Blynk** library with all dependencies (Library Manager).
3. Create your secrets file. Copy `secrets.example.h` to `secrets.h` and fill in your own values. `secrets.h` is in `.gitignore` and must never be committed.

```cpp
// secrets.h
#define BLYNK_TEMPLATE_ID   "your_template_id"
#define BLYNK_TEMPLATE_NAME "Fire or Gas Alert"
#define BLYNK_AUTH_TOKEN    "your_auth_token"

char ssid[] = "your_wifi_name";   // 2.4 GHz network
char pass[] = "your_wifi_password";
```

4. At the top of the sketch, replace the inline credentials with `#include "secrets.h"` (before the Blynk includes).
5. Select your ESP32 board and port, then upload.
6. Open the Serial Monitor at **115200 baud**. Wait about 65 seconds for warm-up and calibration. A status line then prints every 0.5 seconds.

## Blynk setup

1. Create a template named **Fire or Gas Alert** at blynk.cloud.
2. Add datastreams: **V0** gas value (Integer), **V1** flame (Integer 0/1), **V2** status (String).
3. Add events with these exact codes: **gas_alert** and **fire_alert**. Enable mobile notifications on both, then Save and Apply.
4. Create a device from the template and copy its auth token into `secrets.h`.
5. On the phone, build a dashboard with a gauge on V0, an LED on V1 and a label on V2. Allow notifications for the Blynk app.

## Configuration

| Constant | Default | Meaning |
|---|---|---|
| `WARMUP_MS` | 60000 | Gas sensor warm-up time |
| `BASELINE_SAMPLES` | 50 | Clean-air samples for calibration |
| `GAS_MARGIN_PERCENT` | 40 | Threshold margin above baseline |
| `GAS_MARGIN_MIN` | 200 | Minimum margin in ADC counts |
| `CONFIRM_COUNT` | 3 | Readings in a row to start or clear an alarm |
| `FLAME_ACTIVE_LEVEL` | HIGH | Pin level this flame module gives on flame (many modules give LOW, so check yours) |
| `NOTIFY_GAP_MS` | 60000 | Minimum time between repeat notifications |

## Testing
<img width="410" height="718" alt="1" src="https://github.com/user-attachments/assets/0748aa89-de19-405b-b93a-16106b997637" />

Tested with the Arduino Serial Monitor and the hardware. In clean air the gas reading was about 88 to 93 against a threshold of 294, with WiFi and Blynk connected. Presenting flame and smoke to the sensors made the buzzer beep, the red LED flash with it and the blue LED go off. Alarm events were sent to Blynk.

**Success targets for evaluation:** alarm starts within about 2 seconds of confirmed danger, phone alert arrives within about 10 seconds, and 5 out of 5 repeated demonstrations pass. Record your own trial results in `docs/`.

## Simulation

<img width="1517" height="606" alt="Arduno Project Fire and Gas Detection system with alarmSystem" src="https://github.com/user-attachments/assets/bf6e4dbc-bb4f-4626-a30d-26b8ecb0c114" />

The design was validated in Wokwi before the physical build: **https://www.tinkercad.com/things/lpsJt3cLCLU-arduno-project-fire-and-gas-detection-system-with-alarmsystem/editel?returnTo=https%3A%2F%2Fwww.tinkercad.com%2Fdashboard%3Fsource%3Dpwa**. Use a potentiometer in place of the gas sensor and a button in place of the flame sensor.

## Digital Public Goods alignment

- **Open licensing:** code under the MIT License (see `LICENSE`); documents under CC BY 4.0.
- **Documentation:** this README, the project documentation in `docs/`, wiring tables and diagrams.
- **Open data formats:** readings are printed to the Serial Monitor as plain text lines that can be logged to CSV. Blynk is a closed platform, so MQTT with open JSON messages is the planned path to remove that dependency.
- **Do no harm:**
  - *Privacy:* the device collects only gas level and flame state. No personal data is collected.
  - *Security:* WiFi password and Blynk token are kept out of the repository in `secrets.h`. Regenerate the token if it is ever exposed.
  - *Safety:* this is a prototype, not a certified safety device. Do not rely on it as the only protection. Never test with real gas. Use series resistors on the LEDs.

## Safety notes

- Add a 220 to 330 ohm resistor in series with each LED. Without it, the LED and the ESP32 pin can be damaged.
- Keep the 5V gas sensor output behind the voltage divider.
- Test flame detection only with a small flame, at a safe distance, and with permission.

## Limitations

- The MQ-2 needs 1 to 2 minutes to warm up after every power-on.
- Gas readings drift with temperature and humidity.
- Sunlight and other infrared sources can trigger the flame sensor; its range is about 60 cm.
- Remote alerts need WiFi and internet.
- Powered by USB, so it stops in a power cut unless a power bank is used.

## Future improvements

Battery backup, a temperature sensor to confirm fire, SMS alerts with a GSM module, a relay to cut off gas or start a fan, MQTT with open JSON data, and a proper enclosure.

## Repository structure
link: https://github.com/barriemamadu1201-bit/DTECH102_Group3_FinalProject_bit1102_Sem-3/edit/main/README.md
```
.
├── fire_gas_alert.ino
├── secrets.example.h
├── .gitignore            (contains secrets.h)
├── LICENSE
├── README.md
├── docs/                 (project documentation, diagrams, photos, test results)
└── simulation/           (Wokwi project files or link)
```

## Team (Group 3)

| Member | Role |
|---|---|
| Mamadu Barrie | |
| Hawa Bah | |
| Arthur S. Leigh | |
| Ismatu Kamara | |
| Alpha Dumbuya | |
| Veronica Builie | |
| Abdul Rahim Kamara | |

Fill in each member's role before you submit, and let every member commit their own part.

## License

Code: MIT License. Documentation: CC BY 4.0.
