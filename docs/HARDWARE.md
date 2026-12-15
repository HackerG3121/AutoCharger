# Hardware notes — V2.4

## Firmware pin configuration

| Signal | Configuration |
|---|---|
| Relay input | GPIO15 |
| Relay active level | LOW |
| Board target | ESP32 Dev Module |

The source initializes GPIO15 to the active level and sets the software relay state to ON. This is a command-state synchronization only; there is no relay-contact feedback input in the supplied design.

## Safety checklist

- Confirm the relay module's input voltage and logic compatibility with the ESP32.
- Use a transistor/MOSFET driver and flyback protection where required by the relay module design.
- Check boot/reset behaviour because GPIO15 is a strapping pin.
- Keep mains terminals enclosed and separated from low-voltage electronics.
- Use appropriately rated components, fuse protection and strain relief.
- Validate operation with a low-voltage test load before connecting any charger or mains load.
