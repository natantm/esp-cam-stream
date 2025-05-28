# ESP32-CAM Video Streaming Web Server (ESP-IDF)

This project implements a video streaming web server for the ESP32-CAM (AI Thinker) using the ESP-IDF framework. It captures video from the camera and streams it over HTTP, making it accessible from any browser on the same network.

## Features
- ESP32-CAM (AI Thinker) support
- Wi-Fi STA mode connection
- MJPEG video streaming via HTTP
- Simple web server (no authentication)
- Configuration for low-memory (no PSRAM) operation

## Usage
1. **Configure Wi-Fi:**
   - Edit `main/wifi_env.h` and set your `WIFI_SSID` and `WIFI_PASS`.
2. **Build and Flash:**
   - Make sure you have ESP-IDF installed and sourced.
   - Run:
     ```sh
     idf.py build
     idf.py -p /dev/ttyUSB0 flash monitor
     ```
     (Replace `/dev/ttyUSB0` with your serial port.)
3. **Access the Stream:**
   - After boot, check the serial monitor for the assigned IP address.
   - Open a browser and go to `http://<esp32-ip>/`.

## Hardware
- ESP32-CAM AI Thinker module
- No PSRAM required (default config)

