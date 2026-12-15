# Setup and operation — V2.4

1. Upload `AutoCharger_V2.4.ino` to an ESP32 Dev Module.
2. Open Serial Monitor at 115200 baud.
3. Connect the phone/computer to the configured home Wi-Fi and open the Home IP printed by the ESP32; or connect to `AutoCharger-V2` and open `http://192.168.4.1`.
4. Select one of the timer presets or enter a custom duration from 1 to 1440 minutes.
5. START begins the countdown and commands the relay ON. STOP ends the countdown and commands the relay OFF.
6. Manual POWER ON/OFF cancels an active countdown and toggles the relay without a timer.
7. RESET restores the 60-minute selection and commands the relay OFF.

The backup access point and home Wi-Fi are started together. The AP password and home Wi-Fi credentials are configured in the sketch.
