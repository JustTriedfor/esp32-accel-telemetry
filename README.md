# ESP32 accelerometer telemetry

[![Tests](https://github.com/JustTriedfor/esp32-accel-telemetry/actions/workflows/build.yml/badge.svg)](https://github.com/JustTriedfor/esp32-accel-telemetry/actions/workflows/build.yml)

Live flight telemetry for model rockets and RC aircraft. A battery-powered ESP32 in the airframe reads an accelerometer 200 times a second and radios it to a ground station, which serves a live dashboard to any phone or laptop.

**[Try the dashboard](https://justtriedfor.github.io/esp32-accel-telemetry/?demo)** (demo data, no hardware needed)

![The dashboard running on demo data](docs/dashboard.png)

## How it fits together

```
[LIS2DH12] → [ESP32 airframe node, battery] ~~nRF24 2.4 GHz~~> [NodeMCU ground station + OLED]
                                                                   ├─ OLED (8 pages)
                                                                   ├─ Wi-Fi  → phone/PC: http://192.168.4.1
                                                                   ├─ Bluetooth LE → PC (only if the ground station is an ESP32)
                                                                   └─ USB serial CSV → plot_telemetry.py
```

## What's in this folder

| Path | What it is |
|---|---|
| `airframe_node/` | **Flight board firmware.** Reads the LIS2DH12 at 200 Hz and sends it over the nRF24, plus a battery/status packet twice a second. Wi-Fi and Bluetooth are off to save battery. Wiring: `wiring_airframe_node.svg` |
| `ground_station/` | **Ground board firmware.** Receives the radio data. Drives the OLED. Serves the dashboard over Wi-Fi (and Bluetooth on an ESP32). Relays dashboard commands (range, mounting) back to the airframe. Updates over Wi-Fi (NodeMCU). Builds for a bare **ESP8266 NodeMCU v3** with jumper wires (wiring: `wiring_ground_station.svg`) or an **ESP32** (wiring: `wiring_ground_station_esp32.svg`). |
| `accel_dashboard.html` | The dashboard, as a file for Bluetooth: open it in Chrome or Edge and click **Connect Bluetooth** (ESP32 ground station only). The same page is served at http://192.168.4.1 over Wi-Fi. Shows live charts, an attitude indicator, a 3D model view and CSV recording. |
| `models/` | `.obj` models for the 3D view: rocket, RC plane, sensor board. Add your own here. `make_models.py` regenerates the starter models. |
| `plot_telemetry.py` | Live plot and CSV logger for the USB serial stream (`python plot_telemetry.py COM7`). |
| [`cansat/`](cansat/README.md) | A CanSat design around the same electronics, with a script that builds it in Fusion 360. |
| `accel_web/`, `accel_oled/`, `accel_usb/` | Single-board versions (sensor wired straight to one ESP32), kept for bench tests. Wiring: `wiring_usb_direct.svg` |

`radio_link.h` (packet format) and `web_page.h` (dashboard page) exist in more than one sketch folder. Keep the copies identical.

## Setup
0. **Set your Wi-Fi password.** In `ground_station/` (and `accel_web/` if you use it), copy `secrets.example.h` to `secrets.h` and put your own password in it. `secrets.h` is git-ignored. Without it, the firmware builds with the placeholder password and shows a warning. On the ground station this password also protects over-the-Wi-Fi firmware updates, so pick a real one.
1. **Arduino IDE:**
   - Install the board package: **esp32** by Espressif.
   - For the NodeMCU, also add the ESP8266 boards: **File → Preferences → Additional boards manager URLs**: `https://arduino.esp8266.com/stable/package_esp8266com_index.json`, then install **esp8266** in the Boards Manager.
   - Install these libraries: **RF24** (TMRh20), **Adafruit SSD1306** (accept its dependencies), **ESP Async WebServer** (ESP32Async), plus **Async TCP** (ESP32Async) for ESP32 boards and **ESP Async TCP** (ESP32Async) for the NodeMCU.
2. **Airframe node:**
   - Board: *ESP32 Dev Module*, default partition.
   - Flash `airframe_node`.
3. **Ground station (NodeMCU v3):**
   - Board: **NodeMCU 1.0 (ESP-12E Module)**.
   - Flash `ground_station`. On an ESP32 instead: *ESP32 Dev Module* with **Partition Scheme → Huge APP**.
   - The **FLASH** button (D3) changes OLED pages; hold it to reset peaks.
   - After the first flash it can be updated **over Wi-Fi** (below). If its USB chip doesn't work, flash it through an ESP32 acting as a bridge (`serial_bridge/`, `wiring_flash_bridge.svg`). If the bridge gets no reply, swap the two signal wires, because board labels vary.
4. Power both boards. On **both** boards the blue LED is a **packet indicator**: it toggles every 5 packets, so it blinks fast on a clean link, slower as packets go missing, and stays off with no link. The OLED's **RADIO** page shows the last 60 s of link quality, and **LINK** shows the airframe's battery.

## Axes (mounting)
All data is sent in body axes: **X forward, Y right, Z up**. In the dashboard's **Mounting** controls, pick which sensor axis points forward and which points up (or use **Detect up** / **Detect forward**), then **Apply**. The airframe saves it.

## Updating the NodeMCU over Wi-Fi
1. Join the PC to the **ACCEL-xxxx** Wi-Fi network. The password is `WIFI_AP_PASSWORD` in `ground_station/secrets.h`.
2. Arduino IDE: **Tools → Port** shows a network port **accel-ground at 192.168.4.1**. Pick it and click Upload, then enter the same password when asked.
   Or export the compiled binary to `firmware_bin/ground_station_nodemcu.bin` and run `update_ground_station.ps1`.


## Before flight
- **Range:** set it to **±16 g** from the dashboard. The airframe remembers it through power cycles.
- **Radio power:** set `RADIO_PA = RF24_PA_MAX` in `airframe_node.ino`. LOW is for the bench.
- **Range test:** do a walk-away test with the real antenna and airframe.
- **Data rate:** `RF24_250KBPS` in `radio_link.h` gives more range on genuine nRF24L01+ chips. Change it on both boards.
- **Tilt during boost:** the accelerometer can't measure tilt while the motor is pushing, because thrust swamps gravity. Use the tilt and 3D view on the pad and while coasting, not during boost.

## Troubleshooting
| Problem | What to check |
|---|---|
| **"nRF24 not found"** (OLED, or triple LED blink on the airframe) | SPI wiring. 3.3 V from the 3V3 pin. The 10 µF cap at the module. |
| **NO SIGNAL** | Both boards on the same `radio_link.h`. Boards at least ~1 m apart when PA is MAX. Weak power on the nRF (the PA+LNA module needs a clean 3.3 V). |
| **Battery shows n/a** | The divider isn't wired to IO34, or `BATT_RATIO` doesn't match your resistors. |

## License

MIT, see [LICENSE](LICENSE).
