# ESP32 Smart Sensor Monitoring – UpStartInterns Level 4 Capstone

## Overview
An ESP32 reads an analog sensor and sends telemetry over Wi-Fi using MQTT. A browser dashboard subscribes to the MQTT topics and displays live readings. The firmware includes Wi-Fi/MQTT reconnection, an MQTT Last Will status, and a LittleFS queue for readings produced while offline.

## Requirements covered
- Device: ESP32 with analog sensor input.
- Transport: MQTT over Wi-Fi.
- Dashboard: browser-based live telemetry dashboard.
- Power/reliability: regulated supply guidance, timed reconnection, heartbeat LED, MQTT keep-alive, Last Will and local buffering.
- Secrets: Wi-Fi credentials are kept in a local `secrets.h`, excluded by `.gitignore`.
- Deliverables: firmware, dashboard, system diagram and README.

## System diagram
```mermaid
flowchart LR
 S[Analog sensor] --> E[ESP32 firmware]
 P[Regulated 5V supply] --> E
 E <--> Q[LittleFS offline queue]
 E --> W[Wi-Fi]
 W --> M[MQTT broker]
 M --> D[Browser dashboard]
 E --> L[Heartbeat LED]
```

## Hardware and wiring
- ESP32 development board
- Potentiometer (sensor demonstration), breadboard and jumper wires
- Potentiometer outer pins: 3V3 and GND; middle pin: GPIO34.
- Never apply more than 3.3 V to an ESP32 GPIO.

## Software
- Arduino IDE and ESP32 board package
- PubSubClient library
- LittleFS support included with the ESP32 Arduino core
- Modern browser for the dashboard

## Configure secrets
1. Copy `firmware/secrets.example.h` to `firmware/secrets.h`.
2. Enter Wi-Fi SSID/password and set a unique `DEVICE_ID`.
3. Replace `YOUR_DEVICE_ID` in the two MQTT topic strings in `firmware/esp32_smart_sensor.ino` with that same ID.
4. Enter the same ID in the dashboard.
5. Do not commit `secrets.h`; `.gitignore` excludes it.

## MQTT settings
Demo broker: `broker.emqx.io`
- Firmware TCP: port 1883
- Dashboard secure WebSocket: `wss://broker.emqx.io:8084/mqtt`
- Topics: `upstartinterns/DEVICE_ID/telemetry` and `upstartinterns/DEVICE_ID/status`

Example payload:
```json
{"device":"esp32-demo-01","sequence":3,"uptime_ms":15000,"raw":2048,"voltage":1.650,"rssi":-55}
```
The public broker is shared, not private, and not guaranteed available. Use a private broker with authentication and TLS for real deployments. Do not publish personal information or secrets.

## Build and run
1. Install Arduino IDE, ESP32 board support and PubSubClient.
2. Create `firmware/secrets.h` from the example.
3. Open `firmware/esp32_smart_sensor.ino`, select your ESP32 board/port and upload.
4. Open Serial Monitor at 115200 baud.
5. Open `dashboard/index.html` in a browser, enter the same device ID and click Connect dashboard.
6. Rotate the potentiometer; readings should update on the dashboard.

## Power and reliability decisions
- Use a stable regulated 5 V USB supply or suitable regulated 5 V adapter.
- Do not power motors or relays from the ESP32 3.3 V pin.
- Timed Wi-Fi/MQTT retries recover from network interruptions.
- MQTT Last Will marks the device offline if its connection drops unexpectedly; the firmware publishes retained `online` status after connecting.
- LittleFS stores readings before transmission and the firmware attempts to flush queued readings after reconnecting.
- A heartbeat LED toggles once per second.
- For battery operation, use a protected battery/power-management design and measure actual current before estimating runtime.

## Limitations
This demo uses PubSubClient QoS 0. `publish()` success does not prove broker acknowledgement or dashboard receipt. The simple queue is not guaranteed exactly-once delivery and is intended for an educational prototype. Production improvements: QoS 1 plus application-level acknowledgements, bounded storage, robust queue recovery, TLS, broker authentication and monitoring.

## Evidence to capture after real testing
1. Serial Monitor showing Wi-Fi/MQTT connection.
2. Dashboard showing changing live readings.
3. Dashboard showing online device status.
4. Wi-Fi disconnected: serial output showing buffered readings.
5. Wi-Fi restored: serial output/dashboard showing queued readings arriving.

Do not claim hardware testing or evidence until you have actually performed it.

## Repository structure
```text
iot-smart-sensor-capstone/
├── README.md
├── .gitignore
├── firmware/
│   ├── esp32_smart_sensor.ino
│   └── secrets.example.h
└── dashboard/
    └── index.html
```
