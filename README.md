# 4-Wheeled SAR Human Presence Detection Rover (ESP32 / ESP8266 + mmWave Radar)

Unified robotics repository for a **4-wheeled Search-and-Rescue (SAR) rover prototype** built to detect people trapped inside disaster ruins or rubble. Combines an L298N differential-drive rover chassis, **HLK-LD2410 24 GHz mmWave radar** (still & moving human presence through debris), **PIR motion & KY-037 acoustic level sensing**, an **ESP32-CAM MJPEG live video stream**, and both local AsyncWebServer and Blynk telemetry interfaces.

## Repository Structure

| Folder | Hardware Target | Role |
| --- | --- | --- |
| `rover-chassis/` | ESP8266 & ESP32 + L298N + PIR + KY-037 + 16×2 I2C LCD | 4-wheel SAR chassis firmware with manual/auto drive modes, obstacle handling, PIR & sound telemetry via Blynk SuperChart, and on-board LCD diagnostics (see `rover-chassis/README.md` for full pinout & Blynk Virtual Pins). |
| `esp32-hub/` | ESP32-WROOM-32 + HLK-LD2410 (UART2) + KY-037 + L298N | Local AsyncWebServer SAR dashboard streaming live mmWave presence/distance gates, acoustic history, and motor drive controls. |
| `esp32-cam/` | AI-Thinker ESP32-CAM | Standalone HTTP MJPEG video streaming node paired with the SAR rover dashboard. |
| `esp8266-ld2410/` | ESP8266 (NodeMCU / Wemos D1 Mini) | SoftwareSerial diagnostic sketch (38400 baud) for calibrating HLK-LD2410 engineering-mode energy gates. |

## Configuration & Credentials

All hardcoded Wi-Fi credentials, LAN IPs, and Blynk tokens have been scrubbed from source files. Before flashing, configure your own values in the target sketch:

- `YOUR_WIFI_SSID` / `YOUR_WIFI_PASSWORD`
- `YOUR_BLYNK_AUTH_TOKEN` (in `rover-chassis/` sketches)
- `192.168.1.100` (ESP32-CAM stream IP in `esp32-hub/IOT-ESPwroom32-v1.ino`)
