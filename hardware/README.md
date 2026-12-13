# Hardware

PCBs for the clock, generated as KiCad 9 source by Python scripts. Edit the scripts, not the
`.kicad_pcb` files: re-running a script rewrites its board.

| Board | Script | What |
| --- | --- | --- |
| `dial/dial.kicad_pcb` | `gen_dial.py` | The 146 mm front dial: all the artwork, the LED windows, the centre hole |
| `coupon/coupon.kicad_pcb` | `gen_coupon.py` | A 78 × 34 mm test coupon of eight LED-window styles |
| `leds/leds.kicad_pcb` | `gen_leds.py` | The LED board behind the dial: 102 addressable LEDs, and the clock's power hub |

The dial follows mockup **N · 84-LED day ring** in the "Planetary Hours Dial" design canvas: its
SVG units are converted at 23/102 mm per unit (the 46 mm screen is r = 102 there), which puts
the rim at r = 73 mm, as in the design doc.

## Inks

A PCB has three: **gold** (bare ENIG copper where the solder mask is opened), **black** (the
mask) and **white** (silkscreen). LED windows are a fourth: **bare fibreglass**, with copper
and mask cleared on both faces, lit from an LED board behind.

| Dial element | Ink |
| --- | --- |
| Rim, ring lines, slice edges, ticks, star | Gold |
| Compass rose | Each point split down its spine: anticlockwise facet gold, clockwise facet white; diagonals under cardinals, the rose over everything else |
| Ruler band, daytime half of each slice | Gold, with the day ruler's symbol knocked out in black |
| Ruler band, night quarters | Black, with the night ruler's symbol in white |
| Day names | White, bent along the arc of their band |
| Planet names, hour numerals | White (numerals crossing the rose's white facets are knocked out in black) |
| Daytime half of the hour ring | Copper under the black mask (a faint sheen) |
| 84 rim LEDs, 7 star points, 7 star corners, 4 compass tips | Fibreglass windows, each with a 0.5 mm non-plated pinhole drilled through its centre |

Gold edges are defined by the mask openings; the copper underneath extends 0.1 mm further so
small registration errors don't show bare edges.

## Fab notes

- **Thickness 0.8 mm** (in the board stackup): brighter windows than 1.6 mm.
- **Black solder mask, white silkscreen, ENIG finish**, both sides (also in the stackup).
- The centre hole (6.5 mm) clears the hands' tube stack, all K&S telescoping brass (0.014"
  wall): a fixed 5/32" post that holds the screen and carries its 5 V and GND wires, the gold
  hand's 3/16" tube on it, and the hour hand's 7/32" tube (5.56 mm) outside that. Nothing else
  can hold the screen up: the hands sweep the whole gap between the dial and the screen.
- Four M2.5 standoff holes (2.7 mm, non-plated) at 14 mm radius on the diagonals, inside the
  46 mm screen's shadow so they never show. The hands sweep between the dial and the screen, so
  standoffs go *behind* the dial (to the LED board and frame), not in front. Their screw heads sit on the dial's face, inside the hands' sweep: the lowest hand must
  run at least 2.5 mm above the dial (an M2.5 pan head is ~2 mm tall; the 0.8 mm dial can't be
  countersunk). Decided 2026-11-18.
- Balancing copper on the back: a 45° cross-hatch (0.4 mm lines 2.26 mm apart, ~31% copper against
  the front's ~25%), under the back's black mask and clear of the windows, holes and edge. The
  dial is held only near its centre, so a balanced board bows less at the rim (`BACK_HATCH`).
- 102 pinholes, 0.5 mm non-plated (the usual fab minimum for NPTH; `PINHOLE_D` in `gen_dial.py`).
- Silk glyphs are grown by 0.035 mm so Cormorant Garamond's hairlines survive silkscreen.
- Order the coupon at 0.8 mm and 1.6 mm, light it from behind, and pick a window style (and a
  board thickness) before ordering the dial.

## LED board

**Regenerated and filled with KiCad 9.0.9 (2026-12-13):** revised PCB/BOM and the
[DRC report](leds/drc-report.txt) are committed. DRC has zero errors/unconnected pads and
106 documented cosmetic library warnings; see [fab-rules.md](fab-rules.md).
[Changes and remaining checks](../CHANGES-FOR-JES.md) include LED current measurement and
JLC placement preview before ordering.

Same outline, centre hole and standoff holes as the dial, sitting a few millimetres behind it.
It takes the LED positions from `gen_dial.led_sites()`, so a window and its LED can't drift
apart. Assembled by JLCPCB on **both sides**; 1.6 mm, black mask, ENIG (gold) finish, so it can
carry the servo board.

**Front** (facing the dial): only the 102 LEDs and a 100 nF capacitor each, so it stays flat.
Copper: a 5 V pour plus the data tracks, and a small GND island under the regulator.

**Back**: the power hub and connectors, a GND pour, and four M2.5 holes (58 × 23 mm) for the
servo board, currently in the lower half until the hand mechanism is designed (`SERVO_CENTRE`).
No pour copper within 3 mm of any mounting hole on either face, and no track or via within
3.3 mm of one (the generator bends tracks around them), so a screw head or standoff scratched
through the mask can't short anything. The dial's standoffs are at 14 mm radius, 2.7 mm clear of
the servo board's top edge.

The DC jack, the protection FET, TVS, bulk capacitor, J2 and the regulator sit together at the
bottom right, in the band between the star points and the rim LEDs. J3 is just above the centre hole,
J4 just past the servo board's left end (seen from the front). No pour copper under the servo
board's ESP32 antenna (both faces), since its radio links it to the screen board.

| Connector | Part | Pins | Goes to |
| --- | --- | --- | --- |
| J1 12V IN | SMD 5.5 × 2.1 mm DC jack, XKB DC-005-5A-2.0-SMT (C319134), rated 2.5 A (JLCPCB's data; the "5A" in the name is a series code) | centre +12 V, sleeve GND, switch GND | A regulated 12 V brick; revised U2 limits total draw to nominal 2 A (the jack rating itself is not a current limiter). At 6 o'clock, mouth 0.3 mm in from the board edge (so its corners don't overhang): the cord leaves the bottom of the clock |
| J2 12V SERVO | JST XH 2-pin | 1 +12 V, 2 GND | The servo board's barrel jack: a short (10–15 cm, ≥ 22 AWG) lead with a 5.5 × 2.1 mm plug, centre + on pin 1. Use a right-angle plug: a straight one reaches nearly to this board's edge |
| J3 5V SCREEN | JST XH 2-pin, just above the centre hole | 1 +5 V (≈4.7 V, through the SS14), 2 GND | The screen board's 5 V pin (2×14 header J1 pin 4, GND pin 6), wires straight up the centre post |
| J4 LED DATA | HCTL HC-1.25-3PLT (C2845389), 1.25 mm (MX1.25 / PicoBlade-style) 3-pin, surface mount, vertical, on Molex 53398-0371's land pattern (Molex's own part had 6 in stock) | 1 nc, 2 GND, 3 data | The servo board's RGB-LED header H1 (5 V, GND, LED-OUT): a straight 1:1 cable; its 5 V pin lands on nc. Placed 10 mm (courtyard to board edge) past the servo board's left end (seen from the front), where H1's side-entry cable leaves (`J4_CLEAR`), assuming the servo board mounts with its ports, OLED and jacks facing out and its DC jack towards J2. Buzz the cable out: H1's pin-1 end isn't marked. H1 is a 1.25 mm MX1.25/PicoBlade-style header (Waveshare calls it "XH1.25"; checked 2026-11-18: its plug pulls straight out, no latch, so not JST GH), so a double-ended MX1.25 3-pin cable mates with both |

**Power (revised generator).** J1 is still rated **2.5 A continuous**. A regulated 12 V
brick feeds Q1 (AO4407A reverse-polarity protection), then U2 (TPS26600PWPR, C544399).
The eFuse limits the **whole clock**, both J2 and the buck, to nominal 2 A. Two 12k 1%
resistors in parallel set that limit; allow about 2.15 A at the high estimated tolerance
corner. MODE is grounded for active limiting and thermal-shutdown auto-retry. UVLO starts
near 10.12 V; OVP cuts off near 14.28 V. The 100 nF dVdT capacitor gives about 10.4 ms
nominal output ramp at 12 V. Actual controller capacitance/startup loading must be tested.
A stalled hand can brown out/reset the entire clock: this design intentionally cannot supply
the documented 5.4 A simultaneous servo-stall load. Firmware torque limits remain advisable.

Q1 remains essential: U2's RTN, exposed pad and GND are tied together **only because Q1
blocks reversed input**. Removing Q1 requires redesigning RTN and its supporting components.
The 13 V SMAJ13A TVS is present on both the eFuse input and output. Their rated 21.5 V pulse
clamp has margin below the new TPS54302's 28 V input operating limit (30 V absolute).
It does not guarantee the servo rail stays below 14 V during regeneration. Scope hot-plug
and braking transients, including supply/cable variations; a TVS short ahead of U2 is still
an upstream fault requiring the external supply's protection.

U1 is now TPS54302DDCR (C316459). Its **EN is floating**, using the internal pull-up;
EN is NOT tied to 12 V (7 V absolute maximum). The regulator uses 10 µH
MPL-AL5050-100 (C3222598), 75k/10k feedback (5.066 V nominal), a 100 pF feed-forward
capacitor, three 10 µF input and three 22 µF output ceramics. Confirm effective output
capacitance at bias is at least 30 µF and verify loop/load-step behavior. L1 is now 4.8 mm
high; check the complete assembly envelope. Its 4.8 A rated/5.5 A saturation figures are
vendor test conditions, not a measured enclosed-board temperature guarantee.

**LED current ceiling requirement: ≤1.5 A total for all 102 LEDs**, using the conservative
**12 mA per colour channel** case, including logic current. Any driver must enforce a
**global budget limiter at the final output**, after colour/brightness transforms and for
every command, animation and test pattern. A per-pixel limit alone is insufficient; normal
commands must not bypass or raise the total budget.

The supplier documents conflict: 5 mA/channel plus 0.5 mA IC current gives **1.581 A typical**
at full white, while the 12 mA/channel case gives **3.723 A**. Neither resolves the supplied
reel's guaranteed maximum; see [the review's sources](../REVIEW-LEDS.md). For the limiter's
model, reserve 102 × 0.5 mA = 51 mA for logic and limit the sum of RGB channel values to
`floor((1500 - 51) * 255 / 12) = 30791`. Proportional scaling with downward rounding
makes full white at most 100/255 per channel, about **1.491 A total**. Literal 40% brightness
(102/255) would be about 1.520 A including logic, so is slightly too high.

**M2 firmware mitigation is now implemented in `hands/`:** every GPIO23 LED output goes
through the global limiter, and normal commands cannot raise or bypass it. The two controller
LEDs stay dark, followed by D1–D102 in CSV order; all start off. See
[driver commands and build instructions](../hands/README.md). This firmware has not been
flashed or bench-validated here. With the provisional 0.5 A screen allowance, the capped
model totals 2.0 A on the 5 V rail. Confirm LED revision/current, load transients, screen
peaks and enclosed temperatures before treating that budget as validated. M2's bench
validation remains open; JLC still assembles all LEDs and their decouplers.

J3 is fed through D105 (SS14). This blocks screen USB power from feeding back into the LED
rail. It does **not** by itself block externally supplied screen power from reaching a USB
host if that module directly joins its header and USB VBUS: verify the screen's power path
before connecting both supplies. The diode drop, screen voltage, and enclosed U1/U2/L1
thermal performance need bench verification.

**Data chain** (written to `leds/led-chain.csv` with each LED's angle): the servo board's two
on-board LEDs come first, then here: rim LEDs 0–83 clockwise from the start of Sunday's slice
(so chain index = the firmware's `dayRingLed`), then the 7 star points, the 7 star corners and the
4 compass tips, each set clockwise. Jumps between sets go through the back. The input runs from
J4 (through 1k, with a 100k pull-down so LED 0's input doesn't float when the servo board is off)
round the back, crosses to the front in the star ring's one gap (between star
points 6 and 0, which the chain jumps through the back), and comes in to LED 0's DIN.

**Parts not in KiCad's library** live in `footprints/jlc.pretty` (`kicadart.Part` looks there
first):
- The LEDs: XINGLIGHT XL-2020RGBC-WS2812B (C5349955), a WS2812B-protocol LED in the 2020 package,
  because Worldsemi's own WS2812B-2020 (C965555) was out of stock. Footprint drawn from its
  datasheet's recommended pattern and numbered like KiCad's WS2812B-2020 (1 DO, 2 GND, 3 DI,
  4 VDD), which is its datasheet top view turned 180°.
- The DC jack: imported from JLCPCB's part data with easyeda2kicad (in the venv:
  `.venv/bin/easyeda2kicad --footprint --3d --lcsc_id C319134 --output footprints/jlc`),
  converted with `kicad-cli fp upgrade`, pads set from XKB's drawing (rev A1, 2025-07-19). Its
  3D model doesn't show in KiCad's render.

**Placement file.** JLCPCB places its *own* library footprint for each part, and those often
differ from KiCad's: the LEDs and the regulator have pin 1 in the opposite corner (180°), and
connectors are centred where KiCad puts pin 1 at the origin. `jlc_ref.py` downloads JLCPCB's
footprint for every LCSC part (easyeda2kicad, cached in `out/jlc-ref/`), matches its pads to ours,
and records the turn and offset; `cpl.py` (KiCad's Python) writes the CPL from the board with those
corrections. Most need 0° or 180°; the SO-8 FET needs 90°. `jlc_ref.py` has an override table
for parts whose JLCPCB pad numbers don't follow their polarity marks (an earlier SS54 numbered
its cathode end "2"; matching by number would have put it in backwards). A check that places JLCPCB's footprints by the
finished CPL lands every pad on ours (within 0.03 mm for the LEDs, 0.2 mm for the regulator and
diodes, where the two libraries' pads differ in size).

**Reviewed** (2026-11-18) eight times by independent agents against the datasheets: pinouts,
the LED chain, the buck design, JLCPCB rules and stock, the CPL against JLCPCB's footprints, and
the fit with the dial. Their findings are fixed above.

Before ordering:
- Upload `out/leds-jlc/` to JLCPCB's quote page and check every part in the assembly preview.
  The CPL is corrected to JLCPCB's footprints, but the back side relies on the mirrored
  convention (180° − angle) that kicad-jlcpcb-tools and KiBot use; JLCPCB doesn't document it and
  has changed it before. Odd back-side angles (U1 at 330°, Q1 at 258°) make a wrong
  convention obvious in the preview. Check especially: the LEDs (data out at the package's marked
  corner, which is the silk tick), U1's pin-1 dot, Q1's pin-1 dot (at its J2-side, inward corner; pin 4, the gate, is beside its 100k), the SMAJ13A's cathode band towards
  the +12 V side, C114's + at the J2 side, and J2/J3's latches.
- Tell JLCPCB the LEDs are MSL 5 (bake before use) and ask for a reflow peak of 245 °C or less:
  the datasheet recommends 240 ± 5 °C for 6 s (260 °C is the absolute maximum), at most two
  reflows, the second within 8 hours of the first and let them choose the reflow order: the back carries the heavy parts (the 11 mm jack, C114, L1), which shouldn't
  hang upside down through a second pass.
- Recheck stock for every part in the regenerated BOM, especially the new U1, U2 and L1
  listed in `../CHANGES-FOR-JES.md`. The old November stock counts and 4.7 µH fallback
  apply to the previous design, not this 10 µH regulator circuit.
- A round board with parts near the edge may need JLCPCB's break-off rails for assembly. The rim
  LEDs' pads are 0.93 mm from the edge all the way round, so ask for tabs placed between parts,
  and none at 6 o'clock, where the DC jack's mouth is 0.3 mm in from the edge.
- The through-hole connector pins poke ~1.5 mm out of the front: the gap to the dial (and any
  baffle) has to clear them. J3 sits on the back just above the centre hole, where the hand tubes'
  gears will be: move it (`J3_R`) if the gear train needs that space.
- Measure the servo board's hole spacing with calipers (58 × 23 mm, from Waveshare's dimension
  drawing).
- KiCad 9 DRC passed with the warning dispositions in `fab-rules.md`; electrical bench
  validation and JLC placement/paste preview remain outstanding.

## Build

Release baseline: **KiCad 9.0.9 and its matching 9.0.9 footprint library**, Python **3.12**,
with the versions in `requirements.txt`. Scripts accept `KICAD_CLI`, `KICAD_PYTHON`
(the interpreter containing `pcbnew`), and `KICAD_FOOTPRINT_DIR`; Mac and Linux default
paths are discovered automatically. They refuse a mismatched KiCad/pcbnew release.
Set `KICAD_RELEASE` only for a deliberate, fully revalidated toolchain upgrade.
UUIDs still vary between builds; byte-identical PCB files are not promised.
Linux with Docker: `nice -n 19 hardware/rebuild-leds-docker.sh` from the repository root
after installing `requirements.txt` into `hardware/.venv`. This pins the KiCad image digest
and cleans its temporary library extraction. See `fab-rules.md` for the LED rule profiles.


```sh
cd hardware
python3.12 -m venv .venv && .venv/bin/pip install -r requirements.txt
.venv/bin/python gen_dial.py      # -> dial/dial.kicad_pcb
.venv/bin/python gen_coupon.py    # -> coupon/coupon.kicad_pcb
./render.sh dial/dial.kicad_pcb   # DRC + SVG + 3D render into out/ (uses KiCad 9's kicad-cli)

.venv/bin/python gen_leds.py      # -> leds/leds.kicad_pcb, leds-bom.csv, led-chain.csv
./fill_zones.sh leds/leds.kicad_pcb   # fill the copper pours (KiCad's own filler, via its Python)
./render.sh leds/leds.kicad_pcb
./jlc.sh leds/leds.kicad_pcb      # -> out/leds-jlc/: gerbers.zip, bom.csv, cpl.csv for JLCPCB
                                  #    (CPL corrected to JLCPCB's footprints: jlc_ref.py + cpl.py)
```

Boards with parts (`gen_leds.py`) place KiCad's own library footprints (read from the KiCad app),
set their nets, and write tracks, vias and zone outlines; `kicadart.Part` computes pad positions
the way KiCad does, including mirroring for the back. KiCad fills the zones, since its clearance
and island rules decide connectivity; DRC then confirms every pad is connected.

`template.kicad_pcb` is an empty KiCad 9 board with the stackup; scripts append their
`gr_poly`, `gr_circle` and footprint s-expressions to it (`kicadart.py`).

## Fonts

`fonts/` holds Cormorant Garamond (names and numerals) and Noto Sans Symbols (planet
symbols), both under the SIL Open Font License (texts alongside). Noto Sans Symbols has no ☉,
so the Sun is drawn as a ring and dot.
