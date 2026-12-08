# Door Opener (ESP32) — English build

A small WiFi door opener built on a **WEMOS D1 Mini ESP32**. It serves a local
web page on your home WiFi so you can open a door **from your phone**, without
the internet. One combined sketch (`door_combined`) gives you **two ways** to
open the door:

| How you open it | | What happens |
|-----------------|---|--------------|
| **Phone** | Open the web page → tap the big **"Open door"** button (no code). | Green LED + 2 beeps + relay trips to open the door. |
| **Keypad** | Type a **fixed code** (default `1234`) — or the **one-time code** shown on the web page — then `#`. | same, plus you can pass a code to someone. |

Everything runs entirely on your local network (LAN), nothing goes to the internet.

---

## How the hardware behaves

- **Red LED solid** = locked / idle (motor not spinning). This is the default.
- Correct code / tap → **green LED solid** (red off) + **2 beeps** + a **relay**
  trips to open the lock for a few seconds, then releases automatically.
- Wrong code → **red LED blinks** a few times, then back to solid red.
- After a few wrong tries the keypad and web page are locked for a short time
  (brute-force protection).

Your **"tongling"** device (GND / VCC / IN) is the **relay module** — it is the
actual switch that triggers the electronic door lock / motor.

> **Bluetooth note:** this ESP32 also has Bluetooth. It is not used in this
> WiFi sketch yet, but the chip supports it if you want to add a Bluetooth
> unlock option later.

---

## Parts you'll need

Full table in [`hardware/parts-list.md`](hardware/parts-list.md). Quick list:

- WEMOS D1 Mini ESP32 (WiFi + Bluetooth, USB-C)
- 4x4 membrane keypad
- Buzzer module (active or passive)
- Green + red LEDs (with 2× 220 Ω resistors)
- Relay module ("tongling", GND/VCC/IN)
- Power bank / USB adapter (5 V) + USB cable
- Jumper wires

---

## Wiring

Complete step-by-step pin map is in [`hardware/wiring.md`](hardware/wiring.md).
Pin order of use in the code:

| | Pin |
|---|---|
| Green LED | `IO18` |
| Red LED | `IO19` |
| Buzzer `S` | `IO23` |
| Relay `IN` | `IO26` |
| Keypad rows | `IO27, IO25, IO32, IO4` |
| Keypad columns | `IO16, IO21, IO17, IO22` (col 1 & 4 swapped) |

Quick rules:
- LEDs: each `IO18`/`IO19` → **220 Ω** → long leg (+); short leg → **GND**.
- Buzzer: `-`→GND, `S`→IO23, middle→**3.3V**.
- Relay: `VCC`→board **VCC** (~5 V), `GND`→GND, `IN`→IO26. Motor/load: one lead to **NO**, the
  other to **COM** (required), supply the far side from `+` (see [`hardware/wiring.md`](hardware/wiring.md)).
  Set `RELAY_ACTIVE_HIGH` to `false` if your relay module is active-LOW.

> The sketch **does not use IO35** (no battery-voltage measurement), so that pin stays free.

---

## Software setup (Arduino IDE)

1. Install **Arduino IDE 2.x** ([arduino.cc](https://www.arduino.cc/en/software)).
2. **Boards Manager** → install **`esp32` by Espressif Systems**.
   (The old "Arduino ESP32 Boards" package is NOT the one.)
3. **Library Manager** → install **`Keypad`** by Mark Stanley & Alexander Brevig
   (used by the keypad).
4. Pick board **WEMOS D1 MINI ESP32**. If uploading gets stuck, try
   **ESP32 Dev Module** and hold the **BOOT** button while "Connecting…".
5. Use a USB cable that carries **data**, not just power.
6. Open the serial monitor at **115200 baud**.

The combined sketch needs the `Keypad` library (see step 3 above); `WiFi`,
`WebServer` and `ESPmDNS` are built in.

---

## Configure & upload

Open the sketch `src/door_combined/door_combined.ino`, then edit the
**SETTINGS** block at the top of the file:

```cpp
const char* WIFI_NAME = "MyHomeWifi";      // your WiFi name (2.4 GHz only)
const char* WIFI_PASSWORD = "";            // leave "" if no password

const char* FIXED_CODE = "1234";           // keypad code that always works (testing)
const char* PAGE_PIN = "";                 // "" = one-tap browser button, no page PIN

const unsigned long DOOR_OPEN_TIME_MS = 5000;  // how long the motor/lock stays open
const bool RELAY_ACTIVE_HIGH = true;       // set false if your relay is active-LOW
```

Change `WIFI_NAME` / `WIFI_PASSWORD` to **your** network, then **Upload**.

- `FIXED_CODE` lets you open it from the keypad without the website — great for
  testing. Set it to `""` later to only allow the one-time web code.
- `PAGE_PIN` adds an extra PIN on the web page before the Open button.
- `RELAY_ACTIVE_HIGH`: flip to `false` if the relay doesn't trigger (many cheap
  relay modules are active-LOW).

### Find the IP address

After it connects, the serial monitor prints:

```
WiFi connected. IP: http://192.168.1.50
Also at: http://door.local
```

Type that address into your phone's browser (phone must be on the **same WiFi**).

---

## How to use it

### From your phone (tap-to-open)
1. Phone on same WiFi → open `http://<ip>` (or `http://door.local`).
2. Tap **"Open door"**.
3. Green LED + 2 beeps + the door opens, then re-locks.
   (If `PAGE_PIN` is set, enter that first.)

### From the keypad (type a code)
1. Type an accepted code and press `#` to confirm (`*` clears).
   - the **fixed code** (`FIXED_CODE`, default `1234`), or
   - the **one-time code** shown on the web page.
2. Green LED + 2 beeps + the door opens, then re-locks.

> The **one-time code** on the page is handy to hand to a visitor: they type it
> on the keypad. It expires after 60 s — press **"New code"** on the page to make
> a fresh one.
>
> **Bench testing without WiFi:** the keypad accepts the fixed code by itself,
> no web page needed.

---

## Simulate it (no hardware)

On [wokwi.com](https://wokwi.com) you can run the combined sketch in a browser:
1. New ESP32 project.
2. Paste `wokwi/diagram.json` and `wokwi/libraries.txt`.
3. Paste the code from `src/door_combined/door_combined.ino`.

WiFi/Bluetooth are hard to fully test in Wokwi, but the keypad, LEDs, buzzer
and relay wiring logic will run. The `.local` address won't work there.

---

## Project structure

```
door-opener-english/
├── README.md
├── hardware/
│   ├── parts-list.md     # everything you need to buy
│   └── wiring.md         # full pin map and how to connect it
├── src/
│   └── door_combined/    # the one sketch: tap-to-open + keypad + fixed code + relay
└── wokwi/
    ├── diagram.json
    └── libraries.txt
```

Each sketch folder has the same name as its `.ino` so the Arduino IDE opens it
directly.

---

## Troubleshooting

| Problem | What to check |
|---------|---------------|
| Won't upload / "Connecting…" stuck | Real data USB cable; correct COM port; hold **BOOT** while uploading. |
| No web page | Phone on **same WiFi**? The ESP32 is **2.4 GHz only**. Some routers/guest networks isolate devices. |
| Keypad key wrong | Push connectors tight; remap rows/columns to match your keypad's actual wiring. |
| No beep / no LED | Check buzzer `S` to IO23 and middle to 3.3V; LED long leg (+), short leg to GND via 220 Ω. |
| Door doesn't open | Relay `VCC` must be on the board's **VCC** (~5 V), not 3.3 V; motor needs **COM + NO** wired (COM is required); check `IN`→IO26. |
| Page shows wrong code | Codes expire after 60 s — press **New code** and type the fresh one. |

---

## Safety

This is a **learning / test project**, not yet for a real door's security.

- The web page runs on **plain HTTP** (no encryption). Anyone on your WiFi can
  see the traffic and, in the phone version, could try to open the door.
- The one-time code for the keypad is shown in plain text on the page.
- If the door lock runs on **230 V mains**, only connect that side with proper
  knowledge or via an electrician. The ESP32/relay side is low-voltage (5 V).

---

## Ideas to add later

- [ ] Bluetooth unlock (the ESP32 supports it)
- [ ] Store the code instead of showing it on the page
- [ ] Log of who opened the door and when
- [ ] Battery/power measurement & low-power warning
- [ ] Password-protected configuration page

## License

Not decided yet.
