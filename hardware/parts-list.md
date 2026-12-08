# Parts list

Everything here is for one build. Amounts assume one door opener.

| Part | Qty | Notes |
|------|-----|-------|
| WEMOS D1 Mini ESP32 (ESP32-D, "HW-665C/D", USB-C) | 1 | WiFi + Bluetooth, 2.4 GHz only |
| 4x4 membrane keypad | 1 | Enter codes on the device; 8 contacts |
| Buzzer module | 1 | Active **or** passive, both work |
| LED, green | 1 | Status: success / door open |
| LED, red | 1 | Status: wrong code / error |
| Resistor 220 Ω | 2 | One per LED (current limiting) |
| Relay module ("tongling", GND/VCC/IN) | 1 | Triggers the real door lock |
| Power bank / USB adapter (5 V) | 1 | Powers the ESP32 via USB-C |
| USB cable | 1 | Must carry data (not charge-only) for uploading |
| Jumper wires | several | Male–male; for the buzzer also male–female |
| Breadboard / header pins | 1 | To seat LEDs, resistors and relay |

## Optional / if you change things

| | |
|---|---|
| Extra jumpers & resistors | For experimenting |
| Relay's load connection | Wires/connectors for your specific door lock |

## What each part does in this project

- **ESP32** — runs the web page over WiFi and listens for the keypad; drives the
  LEDs, buzzer and relay. (Bluetooth unused in the current sketch, but the chip
  supports it if you add it later.)
- **Keypad** — type the fixed code or the one-time code from the website.
- **Buzzer** — beeps twice when the door opens (extendable for errors).
- **Green / red LEDs** — red solid = locked/idle, red blinks = wrong code,
  green = door opened.
- **Relay (tongling)** — the actual switch that opens the door lock.
