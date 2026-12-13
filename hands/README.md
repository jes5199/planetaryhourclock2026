# Hand drive firmware

Runs on the Waveshare [Servo Driver with ESP32](https://www.waveshare.com/Servo-Driver-with-ESP32.htm)
(an original ESP32, 4 MB flash, CP2102 USB serial) and drives the clock's two hands with Feetech
STS3215 serial bus servos (12 V version).

Status: a serial console for exercising servos and the 102-LED clock board. Taking hand
angles and LED state from the screen board over ESP-NOW comes next.

## Power

The servos run from the board's 5.5 × 2.1 mm barrel jack: 6–12 V, matched to the servos, ≥ 2 A.
The board passes this voltage straight to the servo port. USB alone runs the ESP32, so a scan
finds nothing without the barrel jack. A 10 V brick works with the 12 V servos (they read ~9.9 V
and accept 4–14 V), with a little less torque than at 12 V.

## Clock LEDs and current limit

GPIO23 drives **104 addressable pixels**: the controller's two onboard LEDs, kept dark,
then H1 LED-out → LED-board J4 → D1–D102. J4 uses data/GND; its 5 V pin is unconnected.
The LED board supplies its own LED power. This follows the
[Waveshare schematic](https://files.waveshare.com/wiki/Servo-Driver-with-ESP32/Servo_Driver_with_ESP32.pdf)
and [manual, GPIO23 on p. 22](https://files.waveshare.com/upload/d/d4/Servo_Driver_with_ESP32_User_Manual.pdf).
JLC assembles the LEDs and decouplers; they remain included in the assembly BOM/CPL.

**All LEDs are commanded off at boot.** `led all 255 255 255` requests white, `led off`
clears the frame, and `led 0 255 0 0` sets the first clock LED red without changing the
other requested pixels. Logical indices follow `hardware/leds/led-chain.csv`: rim 0–83
(matches the screen's `dayRingLed`), star points 84–90, corners 91–97, compass 98–101.
Logical LED n is D(n+1), transmitted at wire index n+2. Within each group use the CSV's
chain order, not its separate geometric `index` column.

`lib/led_budget/src/led_budget.h` defines **`kLedCurrentLimitMa = 1500`** for the 102
external LEDs, now OPSCO SK6805-EC20 (C2890036). The limiter uses the selected
[Rev A1 datasheet model](../hardware/led-part.md): **5 mA/channel plus 51 mA logic reserve**.
It scales the sum of all RGB bytes proportionally and rounds down. Full white becomes
241/255 per channel (94.51% PWM), modeled at 1.497 A including logic. Sparse patterns
can retain full intensity. These are typical datasheet currents, not guaranteed maxima.
This is a PWM-average model; measure the actual LED reel and load transients.
The onboard LEDs' dark-state logic load belongs to the servo controller's separate budget.

Every hardware write goes through this final limiter; commands cannot change its ceiling
or access the NeoPixel object. Requested colours remain intact so dimming does not compound.
Future animation/gamma/brightness processing must happen **before** `limitedOutput`.
Firmware enforcement is implemented, but it must be flashed to take effect. No device was
flashed during development. LED current, screen load and enclosed temperatures still need
bench validation; the screen-to-hands lighting protocol remains unimplemented.

## Build and flash

```sh
cd hands
~/.platformio/penv/bin/pio test -e native
~/.platformio/penv/bin/pio run -e servodriver -j 2
~/.platformio/penv/bin/pio run -e servodriver -t upload --upload-port /dev/cu.usbserial-0001
```

Validated with PlatformIO Core 6.2.0, the pinned pioarduino 55.03.312-1 / Arduino-ESP32
3.3.12 platform, and Adafruit NeoPixel 1.12.5. The native limiter suite has four tests,
including 10,000 mixed-colour and near-white frames. The ESP32 release build passed; flashing and physical
current/colour-order checks remain to be done.

Uploads run at 115200 baud: faster transfers came back corrupted on this board.

## Serial console (115200 baud)

The command list prints at boot, followed by a scan of the servo bus.

| Command | Does |
| --- | --- |
| `help` | List the commands |
| `led off` | Clear all clock LEDs; also the boot state |
| `led all <r> <g> <b>` | Fill the clock LEDs; RGB 0–255, globally current-limited |
| `led <index> <r> <g> <b>` | Set logical LED 0–101, then apply the global limit to the whole frame |
| `scan` | Ping every servo ID (0–253) and list the ones that answer |
| `info <id>` | One line of JSON: position, speed, load, current, voltage, temperature, mode, torque, limits |
| `move <id> <pos> [speed]` | Go to a position, 0–4095 per turn, at a speed in steps/s (default 1000) |
| `torque <id> on\|off` | Hold position, or go limp so the servo can be turned by hand |
| `watch <id> [seconds]` | Print the position ten times a second |
| `mode <id> 0\|1\|3` | 0 position (one turn), 1 wheel, 3 step (relative moves). Saved in the servo. |
| `setid <id> <new>` | Give a servo a new ID (1–253). Saved in the servo. |
| `limits <id> <min> <max>` | Angle limits, 0–4095 (factory 0 4095); `0 0` removes them. Saved in the servo. |
| `turn <id> <turns> [speed]` | Step mode only: rotate by whole or fractional turns, + or −, up to about 8 |

## Servo bus

The servo port is on GPIO 18 (RX) and 19 (TX) at 1 Mbaud, half-duplex. `lib/sts` speaks the
Feetech STS packet protocol: `FF FF id len instr params… checksum`, little-endian registers. New
STS3215s all ship as ID 1, so each servo was connected alone and given its own ID:

| ID | Servo | Settings |
| --- | --- | --- |
| 1 | first servo | step mode, no angle limits |
| 2 | second servo (was ID 1; changed with `setid 1 2`) | step mode, no angle limits |

## Going round more than once

A clock hand never stops, but in position mode (mode 0) a servo has one turn of travel, 0–4095:
from 4095 to 0 it swings all the way back. What works on the STS3215 (tested on servo 1):

- `mode 1 3` (step mode: the goal position is a relative move, ±32767 steps, about 8 turns)
- `limits 1 0 0` (with the factory 0–4095 limits still set, step moves are clamped to one turn)
- `turn 1 2 1500` then turned exactly two turns at ~1525 steps/s and ended where it started.

With the limits off, the position register reads past 4095: during that move it counted down
from about 8196 to 4.

Mode and limits live in the servo's EEPROM, which is locked against writes (register 55). Saving
makes the servo slow to reply, so EEPROM writes wait 30 ms, retry, and always re-lock; `info`
shows `eeprom_locked`.

## Link to the screen board (planned): ESP-NOW

The screen board works out where the hands should point; this board moves them. The plan is to
link the two with ESP-NOW (Espressif's direct radio messages between ESP32s: no router, no
network, a few milliseconds, up to 250 bytes), so no cable runs between them.

- **Messages:** the screen board sends both hands' target positions a few times a second. Every
  message carries the full state, so a lost one costs nothing; the servo board holds the last
  position if messages stop.
- **Pairing, once per clock, like Bluetooth:** tap "Pair hands" on the screen board's setup screen
  and press BOOT on the servo board (its OLED shows "pairing…"). The servo board broadcasts
  "unpaired hands here" on each Wi-Fi channel in turn; the screen board answers; both save the
  other's MAC address in flash and from then on talk only to each other, encrypted. Several clocks
  in one room can't steer each other's hands.
- **Channel:** ESP-NOW shares the radio with Wi-Fi, so both boards must be on the same channel.
  When the screen board's setup hotspot is on, it picks the channel; the servo board finds its
  paired screen board again by trying each channel.

**Wired fallback:** the screen board's J10 connector (SH 1.0 4-pin: RX GPIO 44, TX GPIO 43, 3.3 V,
GND) can join the servo bus directly. Wire RX and TX together, through 1 kΩ, to a servo port's
DATA, plus GND; never connect the port's 6–12 V pin. The screen board then answers as a pretend
servo (say ID 200) when this board polls it. DATA is 3.3 V logic (pulled up to 3.3 V on this board),
but the servos' reply level isn't documented, hence the resistor.

**Clock power:** the LED board is the power hub: J2 supplies the servo controller at 12 V,
and J3 supplies the screen through D105. The controller's LED-out header carries data/GND
to J4; its 5 V contact is unconnected on the LED board. See `hardware/README.md` for budgets
and USB backfeed checks.

## Stock firmware

Waveshare's demo firmware was backed up before this was flashed (see the top-level `CLAUDE.md`
for where it is and how to restore it).
