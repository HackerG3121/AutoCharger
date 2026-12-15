# ESP32 Auto Charger Power Cut — V2.4

This repository packages the **V2.4 source supplied in the uploaded Word document**. The firmware and dashboard are kept as V2.4; no V2.5 code or dashboard redesign is included.

## Features

- Startup relay command: ON
- Startup mode: MANUAL (no countdown)
- Default timer: 60 minutes
- Custom timer range: 1–1440 minutes
- Single START / STOP timer control
- Manual POWER ON / OFF control
- RESET to 60 minutes (relay OFF)
- Home Wi-Fi station connection plus ESP32 backup access point
- Local web dashboard and JSON status API
- Timer completion automatically commands the relay OFF

## Hardware and software

- Board: ESP32 Dev Module
- ESP32 Arduino core: 3.3.12 (as specified in the source document)
- Libraries: `WiFi.h`, `WebServer.h` (included with the ESP32 Arduino core)
- Relay output: GPIO15
- Relay logic: active LOW

## Build and upload

1. Open `AutoCharger_V2.4.ino` in Arduino IDE or your ESP32-compatible Arduino environment.
2. Install/select the Espressif ESP32 board package and select **ESP32 Dev Module**.
3. Select the correct serial port.
4. Review the Wi-Fi credentials in the sketch before compiling and uploading.
5. Upload, then open Serial Monitor at **115200 baud**.
6. If the home Wi-Fi connection succeeds, use the Home IP printed in Serial Monitor. Otherwise connect to the backup AP and open `http://192.168.4.1`.

## Network defaults in the supplied source

- Home SSID: Your-wifi-name
- Backup AP SSID: `AutoCharger-V2`
- Backup AP password: `AutoCharge123`

**Security:** The supplied sketch contains the home Wi-Fi password in plaintext. Do not publish this repository publicly in its current form. Keep the GitHub repository private, or replace credentials with placeholders and configure your own credentials before making it public. If the home Wi-Fi password has already been exposed publicly, change it on the router.

## Web API

| Endpoint                 | Purpose                                            |
| ------------------------ | -------------------------------------------------- |
| `/`                    | Web dashboard                                      |
| `/api/status`          | Current relay, timer, mode and network status      |
| `/api/start?minutes=N` | Start timer (`N` from 1 to 1440)                 |
| `/api/stop`            | Stop timer and command relay OFF                   |
| `/api/manual`          | Toggle manual relay power and cancel active timer  |
| `/api/reset`           | Reset duration to 60 minutes and command relay OFF |

## Important hardware safety

- This firmware reports the **commanded relay state**; it does not sense or verify the physical relay contacts or charger output.
- GPIO15 is an ESP32 strapping pin. Verify the relay's behaviour during power-up, reset and boot with the charger disconnected. Use suitable driver circuitry and biasing if required.
- Test first with a low-voltage load. Mains wiring must use a properly rated, enclosed, isolated relay module, suitable fusing and safe clearances. If unsure, have a qualified electrician handle mains wiring.
- Manual POWER ON can leave the charger powered indefinitely. The timer is not a substitute for an independent safety cutoff.
- The dashboard is intended for a trusted local network. Do not expose the ESP32 web server directly to the public internet or configure router port forwarding.

## Repository layout

```text
AutoCharger-V2.4/
├── AutoCharger_V2.4.ino
├── README.md
├── .gitignore
└── docs/
    ├── HARDWARE.md
    └── SETUP.md
```
