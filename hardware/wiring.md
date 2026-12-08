# Wiring

All GPIO numbers below are printed on the **back** of your ESP32 (e.g. `IO18`).
The board is a **WEMOS D1 Mini ESP32** (format "HW-665C/D", USB-C).

Your board has two rows of header sockets on each long side. In the tables the
board is turned so the **USB port is at the bottom**.

> Note: These sketches don't measure battery voltage, so there is no voltage
> divider and **no wire on IO35**. The door just runs the LEDs, buzzer, keypad
> and relay.

## Pin map

| Purpose            | ESP32 pin | Where on the board              |
|--------------------|-----------|---------------------------------|
| Green LED          | `IO18`    | right inner row, 4th from top   |
| Red LED            | `IO19`    | right inner row, 5th from top   |
| Buzzer (`S`)       | `IO23`    | right inner row, 6th from top   |
| Relay `IN`         | `IO26`    | right side, labelled IO26        |
| Keypad row 1 (1 2 3 A)     | `IO27` | left outer row, 2nd from top |
| Keypad row 2 (4 5 6 B)     | `IO25` | left outer row, 3rd from top |
| Keypad row 3 (7 8 9 C)     | `IO32` | left outer row, 4th from top |
| Keypad row 4 (\* 0 # D)    | `IO4`  | left outer row, 6th from top |
| Keypad column 1 (1 4 7 \*) | `IO16` | left inner row, 6th from top |
| Keypad column 2 (2 5 8 0)  | `IO21` | left inner row, 4th from top |
| Keypad column 3 (3 6 9 #)  | `IO17` | left inner row, 5th from top |
| Keypad column 4 (A B C D)  | `IO22` | left inner row, 3rd from top |

The **`VCC`** (supply rail, ~5 V) and **`GND`** pins are near the USB port (left outer row, top area).

## Connections

### Status LEDs (green + red)
- LED **long leg (+)**: to the ESP32 pin via a **220 Ω resistor**.
- LED **short leg (−)**: to **GND**.
- Green: `IO18` → 220 Ω → long leg (+); short leg → GND.
- Red:   `IO19` → 220 Ω → long leg (+); short leg → GND.

### Buzzer module
Works with **active** or **passive** buzzer modules.
- `-` (minus) → **GND**
- `S` (signal)  → **IO23**
- middle pin     → **3.3V**

### Relay module ("tongling", GND / VCC / IN)
This relay switches the load (a motor / door lock) on or off.
- `VCC` → **VCC** pin on the ESP32 (on this board VCC *is* the supply rail, ~5 V)
- `GND` → **GND**
- `IN`  → **IO26**

#### Wiring the motor/load (important)
A relay only completes a circuit between **COM** and **NO** (normally-open) when
it triggers. Wiring the motor to **both NO pins is wrong** — if your module shows
two NO pins they are the same contact, so you would just short the motor across
one switch with no return path. **COM must be connected.** Use exactly one **NO**
plus **COM**:

```
 VCC (+)  ──►  motor lead 1
 motor lead 2 ──►  relay COM    ← COM is required
 relay NO  ──►  GND (−)
```

When the relay triggers, COM joins NO and the motor spins.

> Do NOT leave COM unconnected. With COM floating the circuit is open and the
> motor can never run, no matter what the code is.

#### Sharing VCC / GND (breadboard)
You only have one VCC and one GND pin on the board but the relay, motor and
ESP32 all need power. Use a breadboard (or a small hub) to split them:

```
 ESP32 VCC ─┬─ relay VCC
            └─ motor lead 1 (small motor only)
 ESP32 GND ─┬─ relay GND
            └─ relay NO
```

For a motor that draws noticeable current, **do not** run it through the ESP32's
regulator — power it from the power bank/USB 5 V directly on the breadboard and
keep GND common with the ESP32.

#### Active level
The sketch triggers the relay when `RELAY_ACTIVE_HIGH` is `true` by driving
`IN` high. Many cheap relay modules are **active LOW** (they trigger when `IN`
is low). If the relay does not trigger, set `RELAY_ACTIVE_HIGH = false` at the
top of the sketch.

> **230 V warning:** The relay itself is low-voltage (5 V), but if your load runs
> on mains voltage, only connect that side of the circuit if you know what
> you're doing — or have an electrician do it.

### Keypad (part of the combined sketch)
The membrane keypad has 8 contacts on one plug. Order: holes 1–4 are **rows**,
holes 5–8 are **columns** (hole 1 sits on the side of the row with 1, 4, 7, \*).

| Plug hole | ESP32 pin |
|-----------|-----------|
| 1 (row 1) | IO27 |
| 2 (row 2) | IO25 |
| 3 (row 3) | IO32 |
| 4 (row 4) | IO4  |
| 5 (col 1) | IO16 |   <!-- was IO22, switched with col 4 (ABCD had a bad slot) -->
| 6 (col 2) | IO21 |
| 7 (col 3) | IO17 |
| 8 (col 4) | IO22 |   <!-- was IO16, switched with col 1 -->

If a key reads wrong, use `tools` style keypad diagnostics (see German sibling
project) to remap rows/columns.

### Power
- USB-C port on the ESP32 → USB cable → power bank / USB adapter (5 V).
- The relay coil needs ~5 V — run it from the **VCC pin**, not 3.3V.

## Fritzing / photo tips
A clean order to build:
1. LEDs + resistors → GND and IO18/19.
2. Buzzer → GND, 3.3V, IO23.
3. Relay → VCC, GND, IO26 (see motor wiring above).
4. Keypad → rows/columns.
5. Power.
