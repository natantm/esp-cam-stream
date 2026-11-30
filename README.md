# ESP32-CAM Video Streaming Web Server (ESP-IDF)

This project implements a video streaming web server for the ESP32-CAM (AI Thinker) using the ESP-IDF framework. It captures video from the camera and streams it over HTTP, making it accessible from any browser on the same network.

## Features
- ESP32-CAM (AI Thinker) support
- Wi-Fi STA mode connection
- Raw RGB565 streaming via HTTP in three square resolutions: 96x96, 240x240 and 320x320 (closest native size to 360x360)
- Simple web server (no authentication)
- Uses PSRAM when enabled; without PSRAM only 96x96 (and maybe 240x240) fits in DRAM

## Usage
1. **Configure Wi-Fi:**
   - Copy `main/wifi_env.h.example` to `main/wifi_env.h` and set your `WIFI_SSID` and `WIFI_PASS`.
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
   - Open a browser and go to `http://<esp32-ip>/` for a canvas viewer with size buttons.
   - Raw stream: `http://<esp32-ip>/stream?size=96|240|320` (`360` is an alias for 320). Add `&format=rgb565|rgb888` (default `rgb565`).

## Stream format
HTTP chunked response, `Content-Type: application/octet-stream`, headers `X-Width`, `X-Height`, `X-Pixel-Format: RGB565`.
The body is back-to-back raw frames of exactly `width*height*2` bytes each (96x96 = 18432, 240x240 = 115200, 320x320 = 204800), no delimiters.
RGB565: 2 bytes/pixel, high byte first (`p = (b[0]<<8)|b[1]`). RGB888: 3 bytes/pixel in R,G,B order (frame = `width*height*3`; 96x96 = 27648, 240x240 = 172800, 320x320 = 307200). The sensor always captures RGB565; the ESP expands it to RGB888 row by row, so no extra full-frame buffer is needed. HTTP chunk boundaries carry no meaning. Switching size re-initializes the camera, so one client streams at a time.

## PSRAM
`sdkconfig.defaults` enables PSRAM. If you already have an `sdkconfig`, run `idf.py menuconfig` (Component config > ESP PSRAM) or delete it and rebuild.

## Hardware
- ESP32-CAM AI Thinker module
- PSRAM (included on the AI Thinker board) recommended; required for 320x320


## Project layout
```
main/
  main.c                 app_main: NVS -> Wi-Fi -> HTTP server
  wifi/wifi_sta.[ch]     Wi-Fi STA connection (waits for IP, auto-reconnect)
  camera/camera_pins.h   board pinout (AI Thinker)
  camera/camera_ctrl.[ch] presets (96/240/320), PSRAM/DRAM checks, camera init/deinit
  image/pixel_format.[ch] RGB565/RGB888 formats and RGB565 -> RGB888 conversion
  server/stream_server.[ch] HTTP routes: "/" and "/stream"
  server/viewer_page.[ch]   HTML viewer served at "/"
  wifi_env.h.example     copy to wifi_env.h (git-ignored) with your credentials
client/
  python/espcam_protocol.py  stream receiver + pixel decoding (no GUI)
  python/espcam_viewer.py    Tkinter GUI
  c/espcam_client.[ch]       single-frame capture function (plain C)
  c/exemplo.c                usage example
```

## Clients (`client/`)
- `python/espcam_viewer.py`: Tkinter GUI (needs `numpy`): `python3 espcam_viewer.py <esp32-ip>`. Pick size, format, zoom, save frames. `espcam_protocol.py` can be imported without a GUI.
- `c/espcam_client.h` / `c/espcam_client.c`: `unsigned char *espcam_capture(host, port, size, ESPCAM_RGB565|ESPCAM_RGB888, &w, &h, &len)` returns one frame (malloc'd, `free()` it). Example: `gcc c/exemplo.c c/espcam_client.c -o exemplo`.
