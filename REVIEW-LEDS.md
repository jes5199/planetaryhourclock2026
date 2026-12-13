# LED board review — 2026-12-13

Reviewed commit `cafd2e4d877c910015479905b9a135a9d8bca56b`, principally `hardware/leds/leds.kicad_pcb` and `hardware/gen_leds.py`. **Do not release for ordering yet.** The layout contains sensible protection and decoupling, and its mounting coordinates agree with the mechanical design, but the power-fault budget and manufacturing validation remain open.

“Measured” below means extracted from files or computed geometry, not measurements on physical hardware. “Inferred” means engineering assessment under stated assumptions. “Source” means a repository or vendor statement. No board edits, uploads, orders, commits or pushes were made. Temporary generation was isolated under `/tmp`; heavy operations used `nice -n 19`.

## Must fix or close before ordering

### M1 — Protect the 2.5 A input path against servo faults

**Refs:** J1, J2, Q1; `hardware/gen_leds.py:419`, `:425`, `:429`; `hardware/README.md` Power; `hands/src/main.cpp:87` and `:193`.

**Measured:** There is no fuse or input current limiter in the 18-line BOM. Q1 is reverse-polarity protection, not an overcurrent limiter. The servo supply bypasses U1. The firmware's `torque` command writes torque enable; the examined code does not establish the current/torque cap prescribed by the hardware README.

**Source/calculated:** [JLC's exact jack listing](https://jlcpcb.com/partdetail/XKBConnection-DC_005_5A_2_0SMT/C319134) specifies **2.5 A**, despite “5A” in its name. Using the repository's 2.7 A per stalled servo gives **5.4 A before LED, screen and controller consumption**. That exceeds the jack by over 2×; even one such stall exceeds its continuous rating. These servo currents are repository assumptions, not independently measured here.

**Action:** Establish the complete simultaneous/stall current budget. Add suitably coordinated input/servo-branch current protection, or upgrade the entire connector/copper path and supply. Firmware limits remain useful but do not clear wiring-short or startup faults. Select a fuse/eFuse from its time/current and inrush behavior, not simply a nominal 2.5 A label.

### M2 — Resolve LED identity/current and thermal budget; 1.5 A is not a guaranteed maximum

**Refs:** D1–D102, U1, L1, J3/D104; `hardware/gen_leds.py:49`, `:342`, `:352`, `:358`.

**Source:** The [distributor-hosted Xinglight datasheet](https://mm.digikey.com/Volume0/opasdata/d220001/medias/docus/7696/XL-2020RGBC-WS2812B.pdf), pp. 4–5, gives **5 mA/channel and 0.5 mA IC current as typical**, with no maximum in that table. The [manufacturer-hosted document](https://www.xinglight.cn/uploadfile/202406/374eddfaf51fce5.pdf) has a differing 12 mA output-current entry. These must not silently be treated as interchangeable revisions. JLC currently calls C5349955 “XL-2020RGBC-2812B.”

**Calculated:** At 5 mA/channel plus 0.5 mA logic, 102 LEDs require **1.581 A**, about **8.01 W at 5.0688 V**, leaving **1.419 A** of the nominal 3 A regulator rating for everything else. A 12 mA/channel scenario would require **3.723 A** before the screen; this is a sensitivity case, not an assertion about the supplied reel. Generic 60 mA/WS2812 arithmetic would also be inappropriate for the specified low-current part.

**Inferred:** A 3 A part number alone does not certify enclosed operation. At 2 A output, assumed 90% efficiency implies 1.13 W total converter loss; at 3 A, 1.69 W. Not all that loss is in U1. Its actual junction temperature needs package dissipation and board/enclosure characterization. Confirm L1 saturation/temperature rating and ceramic capacitance under DC bias using exact manufacturer part numbers.

**Action:** Lock the supplier's exact LED revision and maximum current, measure full-white startup and sustained current on samples, budget the screen including USB states, and specify an enforced brightness/current ceiling. Validate regulator, inductor and jack temperatures in the enclosure before a production order; if ordering engineering prototypes first, explicitly retain these as unresolved acceptance tests.

### M3 — TVS protection does not establish a safe regulator input transient

**Refs:** D103/C111/U1/Q1; `hardware/gen_leds.py:446`; `hardware/README.md` Power.

**Source/calculated:** [SMAJ13A C148214](https://www.lcsc.com/product-detail/TVS_Littelfuse_C148214.html) has a **21.5 V clamp at 18.6 A**, above U1's **19 V VIN/EN absolute maximum**. U1's recommended input maximum is **17 V**. [TI datasheet](https://www.ti.com/lit/ds/symlink/tps563201.pdf), §§5.1–5.4, also specifies 125°C maximum recommended junction temperature and 92.6°C/W reference-board thermal resistance. Those are not this board's measured thermal performance.

**Inferred:** C111 and the TVS may successfully suppress the actual hot-plug event, but the README's assertion that the pulse is small enough is not backed by a waveform or bounded source/cable model. Motor regeneration is another condition to examine; Q1 is not reverse-current isolation when on.

**Action:** Bound hot-plug and servo braking transients at U1 VIN/EN, including supply/cable variation. Revise the clamp/input network or choose a higher-voltage regulator if margin cannot be demonstrated. Do not describe the present TVS as guaranteeing a sub-19 V rail.

### M4 — Fresh ERC/DRC and manufacturing-placement sign-off are missing

**Refs:** `hardware/leds/leds.kicad_pcb:2`; `hardware/render.sh:10`; `hardware/jlc.sh`; `hardware/cpl.py:31`; `hardware/jlc_ref.py:95`.

**Measured tool output:**

```text
$ kicad-cli version
7.0.11
$ nice -n 19 kicad-cli pcb drc hardware/leds/leds.kicad_pcb
Maximum number of positional arguments exceeded
Usage: pcb [-h] {export}
$ nice -n 19 kicad-cli sch erc hardware/leds/leds.kicad_sch
Maximum number of positional arguments exceeded
Usage: sch [-h] {export}
```

The committed board declares generator version **9.0**, file version **20241229**. No `.kicad_sch` exists anywhere in this clone. **No successful DRC or ERC was obtained**, and the README's older “0 errors” result is not a current verification. I did not downgrade the board or install a large replacement toolchain on the shared host.

**Action:** Run KiCad 9+ zone fill and DRC on a scratch copy with explicit fabrication rules, archive the report, and inspect every exclusion. Supply a schematic for ERC or explicitly substitute a documented independent netlist/pin-function review. `template.kicad_pro` exists but no `leds.kicad_pro` is committed; its minimum clearance and track width are zero, so merely copying that template is not a sufficient fab rule set.

No committed CPL or JLC reference-cache/correction JSON exists. The CPL code has sensible top/bottom correction formulas, but its numerical results and supplier orientation were **not independently validated** in this review. The supplier preview remains a release gate, especially D1–D102, U1, Q1, D103, D104, C111 and connector latches. No upload was performed. `jlc_ref.py` only prints a warning for pad-fit error >0.3 mm and still emits corrections: make poor fits a hard failure.

## Should fix

### S1 — Make generation portable and reproducible

**Refs:** `hardware/kicadart.py:256`, `:369`, `:485`; `hardware/requirements.txt`; `hardware/fill_zones.sh`; `hardware/jlc.sh`.

**Measured:** Unmodified generation in a scratch copy failed with `FileNotFoundError` for `/Applications/KiCad/KiCad.app/Contents/SharedSupport/footprints/Capacitor_SMD.pretty/C_0402_1005Metric.kicad_mod`. Overriding only `KICAD_FOOTPRINTS` in memory to `/usr/share/kicad/footprints` allowed completion: **227 parts, 113 nets**. The generated BOM and chain CSVs matched the committed files byte-for-byte; all 235 footprint placements matched after angle normalization, and all 1,118 segment and 222 via geometry/net signatures matched after parsing numeric formatting. This used installed KiCad 7 footprints, not the original KiCad 9 library, so it is not a faithful release rebuild. Old-library reference fields also differ from the generator's expected property representation.

**Answer to source-of-truth question:** Yes: `hardware/README.md` explicitly says edit generators; LED sites come from `gen_dial.py`. **No: exact byte reproduction is not supported.** Objects receive `uuid.uuid4()` identifiers, library/font/geometry dependencies are not all pinned, and zone filling rewrites formatting and adds filled polygons. A literal generator run also leaves zones unfilled, unlike the committed board.

**Action:** Parameterize tool/library locations, pin KiCad/library and Python package versions, use stable IDs or a documented semantic comparison, and archive the filled-board DRC and CPL inputs together. Ensure `jlc.sh` checks zone freshness and DRC instead of exporting whatever board it is given.

### S2 — Confirm data interface and power sequencing at D1

**Refs:** J4, R4=1 kΩ, R5=100 kΩ, D1; `hardware/gen_leds.py:487`.

**Measured:** J4 pin 1 is unconnected, pin 2 GND, pin 3 data; it cannot feed the LED rail from the controller. Data runs **5.24 mm before R4 and 109.72 mm after R4**. There is no dedicated level shifter. The intended source is the servo board's second LED DOUT, not a bare ESP32 GPIO; verify that actual header signal and cable pin order.

**Source/calculated:** The distributor LED datasheet cited above gives VIH=0.5×VDD, so direct 3.3 V is not automatically incompatible with that revision (threshold 2.53 V nominal here). At 800 kbit/s, 104 LEDs including the controller's two consume **3.12 ms plus reset** per frame; that datasheet requires >80 µs reset. The chain is not intrinsically too long because each LED regenerates data.

**Inferred/action:** Scope D1 DIN through the actual cable with white-load switching and servo motion. For an illustrative 30 pF input/trace load, 1 kΩ gives a 30 ns time constant; actual cable/input capacitance is unknown. Check edges rather than replacing R4 blindly. Powered data into an unpowered D1 can still inject a few mA through the resistor; it limits current but does not guarantee legal injection. Use a powered-off-tolerant buffer/isolation if needed, and verify all controller USB/12 V startup orders.

### S3 — Manufacturing process and stock need a fresh confirmation

**Refs:** all BOM rows; `hardware/README.md` Before ordering; custom footprints in `hardware/footprints/jlc.pretty`.

**Measured:** BOM has **18 distinct part codes, 227 unique populated references**, all present on the board: **204 front, 23 back**. Eight extra footprints are mounting holes. The front has D1–D102 and one 100 nF C1–C102 each. All 222 vias use 0.6 mm diameter/0.3 mm drill (0.15 mm nominal annulus). These dimensions alone are not a clearance/registration pass.

**Source:** [JLC assembly capabilities](https://jlcpcb.com/capabilities/pcb-assembly-capabilities) require **Standard** for double-sided placement, with rails and fiducials. The 146.12 mm board fits their Standard size envelope. Their [LED listing](https://jlcpcb.com/partdetail/XL-2020RGBC-WS2812B/C5349955) labels C5349955 Extended, Standard Only, MSL 3, whereas the distributor datasheet says MSL 5 and recommends 240±5°C/6 s. Resolve the moisture/reflow discrepancy for the supplied reel. J1 is also confirmed Extended. Live stock quantities and classification for the other 16 BOM codes were not reliably established; the README's November counts are not current reservations. C1525 appears basic in a [third-party parts snapshot](https://lrks.github.io/jlcpcb-economic-parts/index.html), which is not supplier confirmation.

[JLC's published pricing](https://jlcpcb.com/help/article/pcb-assembly-price) lists double-sided Standard setup $51.12 plus $16.42 stencils, **$67.54 before boards, parts, feeders and placement**; this is not a quote. Clarify whether J2/J3 are hand-installed locally or assembled by JLC: they appear in the BOM despite generator comments saying hand-soldered. Confirm rail/tab positions between rim LEDs and away from J1; confirm heavy-back-part reflow order and LED moisture handling. No current stock or footprint substitution is approved by this review.

### S4 — Transfer mechanical envelopes into PCB checks

**Refs:** H1–H8, J3/J4; `hardware/gen_leds.py:39`, `:601`; `hardware/kicadart.py:494`; external `servo-clock-gears/servo_frame.scad:90–126` and README.

**Measured agreement:** Both PCB outlines have radius **73.0588 mm**, centre bore **6.5 mm**. Relative to board centre, H1–H4 are **(±9.8995, ±9.8995) mm**, radius 14, diameter 2.7. H5–H8 are **(±29, 19/42) mm**, matching 58×23 spacing about (0,30.5). Convert PCB +y down to frame +y up before comparing. The frame's radius 73.06 differs only by rounding. No mounting-pattern mismatch was found.

**Measured limited checks:** Minimum routed-track copper-edge distance to any mounting-hole centre is **3.242 mm**. No track or via intersects the intended antenna rectangle x=±11, y=13..23.5 mm. No back-footprint origin lies inside the controller rectangle or USB plug rectangle. These origin tests do **not** prove full body/plug collision clearance.

**Inferred/action:** The PCB rule areas forbid pours only: tracks, vias, pads and footprints are explicitly allowed. Add enforced component/antenna/plug envelopes so later edits cannot invalidate the arrangement. The frame README's Plan A uses 13 mm rear/3 mm front gaps, while the selected Plan B uses **15 mm rear/5 mm front**, with an 18 mm controller end accommodated by a notch. This is a stack variant, not a hole mismatch. Keep the variant explicit. J3's assumed 16 mm plugged depth needs its frame window; controller depth, USB cable, J2 right-angle lead and J4 cable must be checked with actual mated connectors. At the stated 1.5 mm pin protrusion, Plan B's 5 mm front gap leaves 3.5 mm nominal clearance. The frame checker explicitly does not model these pins.

## Nice to have

- **Test access (J4/D1/U1/J3):** Add labeled test pads for raw/protected 12 V, 5 V, GND, first DIN and final DOUT. Provide a bring-up sequence with current limiting, full-white/ripple testing and servo disconnect capability.
- **Power documentation (`gen_leds.py:391–414`):** Record measured voltage drop and temperature at the furthest LED and J3. Four output vias and broad pours help, but the 0.8 mm output neck and 0.6 mm input feed still need load validation. At assumed 35 µm copper, a 0.8 mm trace is approximately 0.62 mΩ/mm: a hypothetical 10 mm at 3 A drops 18.5 mV and dissipates 56 mW. This is a resistance example, not an IPC ampacity certification or measured path loss. Check both return and supply bottlenecks.
- **Documentation consistency:** The root README still suggests a ≥3 A brick without emphasizing J1's lower continuous rating. The mechanical README also records changed arbor/post sizes; the 6.5 mm board bore still clears the stated 7/32-inch outer tube, but wire routing through the smaller post needs coordination.

## Positive checks and remaining limits

U1's six pad nets match its documented pin functions. R1/R2=56k/10k produce a nominal **0.768×6.6=5.0688 V**. Q1 has drain to input, source to protected rail, gate pulled toward GND: the intended reverse-polarity topology is present. D103 cathode is on protected 12 V. D104 cathode is on the screen output, blocking screen USB backfeed into this board. It does not by itself prove isolation inside the screen module between its external power input and USB host; verify that module's power path.

Input capacitors C103–C106, bootstrap C107, three output capacitors C108–C110 and bulk C111 are present. Filled 5 V/GND pours and the regulator ground island exist in the committed file. These are positive topology/file checks, not electrical continuity, thermal, EMC or DRC certification. No physical prototype, current waveform, assembly preview or successful KiCad 9 DRC was available in this review.
