# ⚡ ESP32 Auto Charger Power Cut — V2.4

A Wi-Fi controlled charger timer built on the ESP32. It switches a relay to cut power to a charger after a set time, so devices don't stay plugged in overnight. Everything is controlled from a mobile-friendly web dashboard served by the ESP32 itself — no cloud, no app.

## Features

- Countdown timer from **1 to 1440 minutes**, default **60**
- Quick presets (15, 30, 45, 60, 90, 120, 180, 240 min) plus a custom time input
- Single **START / STOP TIMER** button
- **Manual POWER ON / OFF** that cancels any running timer
- **RESET** to 60 minutes (relay OFF)
- Live dashboard: progress ring, relay state, Wi-Fi status and IP address
- Home Wi-Fi connection **plus** a backup access point
- Relay is ON at boot in manual mode (no countdown)
- Timer completion automatically turns the relay OFF
- JSON status API for automation
- No extra libraries needed

## Hardware

| Part                   | Notes                                |
| ---------------------- | ------------------------------------ |
| ESP32 Dev Module       | Any ESP32 dev board                  |
| 1-channel relay module | Active-LOW by default (configurable) |
| Charger / load         | Switched through the relay contacts  |

**Wiring**

| ESP32                      | Relay module |
| -------------------------- | ------------ |
| GPIO 15                    | IN           |
| 5V / 3V3 (per your module) | VCC          |
| GND                        | GND          |

## Software requirements

- Arduino IDE (or any ESP32-compatible Arduino environment)
- Board: **ESP32 Dev Module**
- ESP32 Arduino core: **3.3.12**
- Libraries: `WiFi.h`, `WebServer.h` (both included with the ESP32 core)

## Setup

1. Open the `.ino` file in Arduino IDE.
2. Enter your home Wi-Fi credentials:
   ```cpp
   const char* HOME_SSID = "your-wifi-name";
   const char* HOME_PASS = "your-wifi-password";
   ```
3. (Optional) Change the backup access point name and password:
   ```cpp
   const char* AP_SSID = "AutoCharger-V2";
   const char* AP_PASS = "AutoCharge123";
   ```
4. If your relay module is active-HIGH, change:
   ```cpp
   #define RELAY_ACTIVE_LOW false
   ```
5. Select **ESP32 Dev Module** and the correct serial port, then upload.
6. Open Serial Monitor at **115200 baud** to see the IP address.

## Usage

Open the dashboard in a browser:

- **Home Wi-Fi:** `http://<ESP32-IP>` (printed in Serial Monitor and shown on the dashboard)
- **Backup AP:** connect to `AutoCharger-V2`, then open `http://192.168.4.1`

### Controls

| Button             | Action                                                                                          |
| ------------------ | ----------------------------------------------------------------------------------------------- |
| START / STOP TIMER | Starts the countdown with the selected time and turns power ON, or stops it and turns power OFF |
| POWER ON / OFF     | Manual toggle with no timer; cancels any active countdown                                       |
| RESET TO 60 MIN    | Stops everything, restores the 60-minute default and turns power OFF                            |

### Behavior

| Event           | Relay   | Mode                    |
| --------------- | ------- | ----------------------- |
| Boot            | ON      | Manual, no timer        |
| Timer start     | ON      | Timer                   |
| Timer completes | OFF     | Idle ("Time completed") |
| Timer stop      | OFF     | Idle                    |
| Manual toggle   | Toggles | Manual                  |
| Reset           | OFF     | Idle                    |

## Web API

All endpoints use `GET` and return JSON (except `/`, which serves the dashboard).

| Endpoint                 | Purpose                                                                               |
| ------------------------ | ------------------------------------------------------------------------------------- |
| `/`                    | Web dashboard                                                                         |
| `/api/status`          | Current relay, timer, mode and network status                                         |
| `/api/start?minutes=N` | Start the timer for `N` minutes (1–1440); omit `minutes` to reuse the last value |
| `/api/stop`            | Stop the timer and turn the relay OFF                                                 |
| `/api/manual`          | Toggle manual relay power and cancel any active timer                                 |
| `/api/reset`           | Reset duration to 60 minutes and turn the relay OFF                                   |

Example `/api/status` response:

```json
{
  "relay": true,
  "running": true,
  "completed": false,
  "manual": false,
  "remaining": 3540,
  "minutes": 60,
  "homeConnected": true,
  "ssid": "HackerG",
  "homeIP": "192.168.1.50",
  "apIP": "192.168.4.1"
}
```

An invalid timer value returns HTTP `400` with `{"error":"Timer must be 1-1440 minutes"}`.

## Configuration

| Constant                          | Default          | Description            |
| --------------------------------- | ---------------- | ---------------------- |
| `RELAY_PIN`                     | `15`           | Relay control GPIO     |
| `RELAY_ACTIVE_LOW`              | `true`         | Relay trigger polarity |
| `DEFAULT_MINUTES`               | `60`           | Default timer length   |
| `MIN_MINUTES` / `MAX_MINUTES` | `1` / `1440` | Allowed timer range    |

## Safety

> ⚠️ The relay switches mains voltage. Only work on mains wiring if you are qualified, and keep everything in an insulated enclosure.

- The firmware reports the **commanded** relay state. It does not sense the physical relay contacts or charger output.
- GPIO15 is an ESP32 strapping pin. Check the relay's behavior during power-up, reset and boot with the charger disconnected.
- Test with a low-voltage load first. Mains wiring needs a properly rated, isolated relay module, suitable fusing and safe clearances.
- Manual POWER ON can leave the charger powered indefinitely. This timer is not a substitute for an independent safety cutoff.

## Security

- The web API has **no authentication**. Anyone on the same network can control the relay, so use it on a trusted local network only.
- Never expose the ESP32 to the internet or set up router port forwarding.
- Change the default backup AP password before deploying.
- Do not commit your real Wi-Fi credentials to a public repository.

## Notes

- Timer state is not saved. After a power loss the relay starts ON in manual mode.
- The countdown uses `millis()` with unsigned arithmetic, so it is safe across the 49-day rollover.
