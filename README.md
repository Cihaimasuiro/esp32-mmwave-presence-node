# ESP32 mmWave Presence & Camera Node

Embedded Arduino/C++ sketches for a multi-node robotics/SAR presence prototype combining **HLK-LD2410 24 GHz mmWave radar**, **KY-037 acoustic level sampling**, **L298N differential motor control**, and an **ESP32-CAM MJPEG stream server**.

## Sketches

- `esp32-hub/IOT-ESPwroom32-v1.ino` — ESP32-WROOM-32 AsyncWebServer control dashboard reading HLK-LD2410 presence/distance over UART2, KY-037 sound levels on GPIO 34, and L298N PWM drive pins.
- `esp32-cam/ESP32Cam.ino` + `camera_pins.h` — Standalone ESP32-CAM HTTP video stream node paired with the hub dashboard.
- `esp8266-ld2410/HLKLD2410.ino` — ESP8266 SoftwareSerial diagnostic sketch (38400 baud) for calibrating HLK-LD2410 engineering gates.

## Configuration

Replace `YOUR_WIFI_SSID`, `YOUR_WIFI_PASSWORD`, and `192.168.1.100` in the sketches before flashing.
