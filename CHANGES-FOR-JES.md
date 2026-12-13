# LED power changes for jes — 2026-12-13

The revised generator, **KiCad 9.0.9 regenerated/filled LED PCB**, BOM and DRC report are now on `main`. DRC: **0 errors, 0 unconnected pads; 106 documented cosmetic library warnings**. Gerbers, drills, BOM, chain CSV and the 239-part CPL were generated locally under ignored `hardware/out/leds-jlc/`. Nothing was uploaded to JLC or ordered. **LED current measurement and JLC placement preview remain required before ordering.** The dial and coupon are unaffected and were not regenerated.

## What changed

**M1 — Whole-clock input current protection.** Q1 still provides reverse-polarity protection. Its source now feeds a separate `+12V_PRE` net, then new U2, TPS26600PWPR. Both J2 and the buck are on the eFuse output. The old copper path was split so neither the trace nor the local output pour bypasses U2. A three-via transition at each end takes the input link across the front; four ground vias cool U2's exposed pad. KiCad 9 filling exposed ground pockets around the eFuse dividers/input bypass and the buck feedback divider. Explicit front-layer ground bridges and four additional ground vias now connect them.

Two 12k 1% resistors in parallel set **2.0 A nominal**. A calculation using a conservative 6% IC error envelope plus resistor tolerance gives **2.141 A**, below J1's 2.5 A continuous rating; that envelope is an engineering estimate requiring verification, not a new TI specification. This deliberately rejects the documented **5.4 A two-servo stall** case. MODE is grounded for active current limiting followed by thermal shutdown/auto-retry. A jam may reset the whole clock. Normal operation should stay below about **1.8 A total input**; firmware torque limiting remains necessary for smooth operation. The input lead/jack and upstream TVS remain dependent on the brick's short-circuit protection for faults ahead of U2.

UVLO is nominal **10.115 V rising**, OVP **14.28 V rising**, and the 100 nF dVdT capacitor gives a nominal **10.4 ms ramp at 12 V**. Resistor and comparator tolerances put estimated OVP rising around **13.77–14.97 V**, including 100 nA leakage allowance. Measure startup with the actual controller capacitors and loads. Q1 must remain: tying U2 RTN to system GND is valid here only because Q1 prevents reverse input. See [TI TPS2660 datasheet](https://www.ti.com/lit/ds/symlink/tps2660.pdf), pin functions and application sections.

**M3 — Regulator transient margin.** U1 changes from TPS563201 to **TPS54302DDCR**, rated for 28 V operating input, 30 V absolute maximum. The 13 V TVS's rated 21.5 V pulse clamp now has **6.5 V operating / 8.5 V absolute-rating margin**, before wiring overshoot. A second SMAJ13A clamps U2's input, while the original protects the output. Scope actual spikes; these components do not make the assembly a 24 V-input product and do not guarantee the servos see <14 V during braking.

The new buck has the same six pin functions but **EN is only 7 V absolute maximum**, so its former VIN connection is removed; its internal pull-up enables it. Feedback changes to 75k/10k for **5.066 V nominal**; a 100 pF feed-forward capacitor gives a **21.22 kHz zero**. Three 22 µF output capacitors remain; require at least **30 µF effective capacitance at bias**, then test stability/load steps. See [TI TPS54302 datasheet](https://www.ti.com/lit/ds/symlink/tps54302.pdf), especially ratings, EN and output-filter selection.

**M2 — Board-side mitigation and firmware enforcement implemented; bench validation open.** L1 becomes a 10 µH **MPL-AL5050-100**, appropriate for the new 400 kHz converter, with 43.5 mΩ maximum room-temperature DCR, 4.8 A typical thermal current and 5.5 A typical saturation current. It is **4.8 mm tall**. Its local footprint follows the manufacturer's 4.7 mm pad height, 4.5 mm outer span and 2 mm gap; pad centres use JLC's rounded ±1.63 mm. At 3 A load, 21.5 V input, minimum frequency, −20% inductance tolerance and an additional 30% inductance reduction, calculated peak is **4.192 A**. This is a design check, not an overload/short-circuit qualification; the buck's maximum current-limit peak can exceed the inductor's typical Isat. Check fault recovery and temperature. [MPS datasheet](https://www.monolithicpower.com/en/documentview/productdocument/index/version/2/document_type/Datasheet/lang/EN/sku/MPL-AL5050-100).

D1–D102 now use **OPSCO SK6805-EC20, C2890036**, approved by jes, assembled by JLC along with their decouplers. The selected Rev A1 (2025-08-25) sheet specifies 5 mA/channel typical and 0.5 mA logic typical. See [datasheet, footprint and orientation details](hardware/led-part.md). This resolves the part selection; **bench validation remains open**. The matching local footprint uses 1 GND, 2 DIN, 3 VDD, 4 DOUT, preserving LED centres and rotations. `hands/` now includes the first LED-chain driver: GPIO23 → two permanently dark onboard LEDs → LED-out JST → J4 → D1–D102. It sends all-off at boot, with `led off`, `led all <r> <g> <b>` and `led <0-101> <r> <g> <b>` serial commands. Logical indices follow `led-chain.csv`, including rim indices 0–83 matching the screen's `dayRingLed`. No hardware has been flashed here; the screen-to-hands lighting link is still future work.

**Implemented ceiling: `kLedCurrentLimitMa = 1500`**, in `hands/lib/led_budget/src/led_budget.h`, for all 102 external LEDs using the selected 5 mA-per-channel typical model. The private hardware-output path always applies one global RGB-sum budget immediately before writing the chain. Normal commands cannot bypass or raise it. Future colour/brightness transforms and animations must use this path before the limiter; per-pixel limiting alone is insufficient.

Reserve **51 mA** for 102 × 0.5 mA LED logic current. The RGB-sum ceiling is
`floor((1500 - 51) * 255 / 5) = 73899`. Global scaling and downward rounding yield
full white at **241/255 (94.51% PWM), 1.497 A modeled total**, versus 1.581 A uncapped.
These datasheet figures are typical, not guaranteed maxima. With a provisional 0.5 A
screen allowance, the capped budget totals **2.0 A on 5 V**. Bench current, transients,
screen peaks and thermal validation remain necessary. The model limits PWM-average
current, not instantaneous pulses. The two dark onboard LEDs use the controller's budget.


**S1 — Rebuild portability and checks.** Library paths are discovered on Mac/Linux and support `KICAD_FOOTPRINT_DIR`. Release scripts share `kicad_env.sh`, default to **KiCad 9.0.9**, and reject a CLI/pcbnew version mismatch. Python 3.12 and direct generator dependencies plus NumPy are pinned. The library must match the KiCad release. The Linux rebuild script pins the Docker image digest, including its libraries. A deliberate toolchain upgrade can set `KICAD_RELEASE`, but requires a fresh review. UUIDs are still random. `jlc.sh` now refills zones and stops on DRC errors before export; it resolves the input path before changing directories. `jlc_ref.py` stops on a missing/poor (>0.3 mm) pad fit instead of silently emitting a suspect CPL.

## Parts to source

JLC listings were checked on 2026-12-13. Listed does not mean stock is reserved; live quantity was not reliably available for every part. Recheck stock and exact manufacturer before ordering; do not substitute by footprint alone.

| Change | Part / JLC code | Purpose |
|---|---|---|
| Replace D1–D102 | [SK6805-EC20 — C2890036](https://jlcpcb.com/partdetail/SK6805-EC20/C2890036) | 5 mA/channel typical addressable 2020 RGB; Extended |
| Replace U1 | [TPS54302DDCR — C316459](https://jlcpcb.com/partdetail/TexasInstruments-TPS54302DDCR/C316459) | 28 V / 3 A buck; Extended |
| Add U2 | [TPS26600PWPR — C544399](https://jlcpcb.com/partdetail/TexasInstruments-TPS26600PWPR/C544399) | HTSSOP-16 exposed-pad eFuse; Extended |
| Replace L1 | [MPL-AL5050-100 — C3222598](https://jlcpcb.com/partdetail/3785617-MPL_AL5050100/C3222598) | 10 µH inductor; Extended |
| Replace R1; add UVLO upper resistor | [75k 1% — C25798](https://jlcpcb.com/partdetail/26541-0402WGF7502TCE/C25798) | Feedback and UVLO |
| Add two ILIM resistors | [12k 1% — C25752](https://jlcpcb.com/partdetail/0402WGF1202TCE/C25752) | Parallel 6k effective; Basic |
| Add C111 | [100 pF C0G — C1546](https://jlcpcb.com/partdetail/0402CG101J500NT/C1546) | Feedback feed-forward; Basic |
| Additional existing part codes | C25744 (10k), C25741 (100k), C1525 (100 nF), C307331 (100 nF/50 V), C148214 (SMAJ13A) | Limiter dividers, ramp, input bypass and extra TVS |

Reference numbers shift: **D103 input TVS, D104 output TVS, D105 screen Schottky; C111 feed-forward, C112 ramp, C113 input bypass, C114 bulk**. Read the new BOM after regeneration, not the old board's references. J2/J3 remain through-hole and need their assembly/hand-solder choice confirmed.

## Checks completed here

- Hands firmware: `pio test -d hands -e native` passed **4 tests**, including all-off/full-white, all 102 index mappings, budget boundary cases and 10,000 randomized mixed-colour and near-white frames. Verified CSV groups and rim indices against `dayRingLed`.
- `pio run -d hands -e servodriver -j 2` built the ESP32 firmware successfully with the repository's pinned pioarduino **55.03.312-1**, Arduino-ESP32 **3.3.12**, and pinned **Adafruit NeoPixel 1.12.5**. RAM **23,404 bytes (7.1%)**, flash **311,053 bytes (23.7%)**. Build/tests ran at nice 19; no upload/flash was performed. PlatformIO core, packages and installation caches are under `/mnt/extended_storage`; no toolchain downloads use root scratch.

- Python 3.12.3 with pinned requirements and KiCad 9.0.9 libraries: **239 populated parts / 119 nets**. BOM and chain CSV regenerated; chain order/coordinates are unchanged. CSV line endings are normalized to LF.
- `check_led_power.py` passed its pin/net, rail separation, current-setting and decoupling assertions. The earlier U1/U2/J2/R2 filled-board net review passed; the selected-LED rebuild additionally checked all 102 LEDs’ four pad nets, exact centre/rotation preservation, part codes and corrected CPL rotations against the filled board. No schematic exists, so ERC/schematic parity is unavailable.
- Filled **15 zones** with KiCad 9.0.9. Full DRC: **0 errors, 0 unconnected pads, 106 library-mismatch warnings, 0 exclusions**. See [hardware/leds/drc-report.txt](hardware/leds/drc-report.txt) and [fab rules and warning dispositions](hardware/fab-rules.md). These warnings are intentional silkscreen removal on C1–C102 and negligible coordinate rounding on D103–D105/C114.
- Explicit JLC 2-layer/1 oz fabrication profiles are now copied by the generator before filling. Zero-minimum template rules are no longer used for the LED release.
- All **21 JLC part-code pad fits** passed with the KiCad 9 library; worst residual 0.200 mm (SMAJ13A). LEDs 0.050 mm/270°; U1 0.063 mm/180°, U2 0.008 mm/90°, L1 0.000 mm/0°. The fitter does not establish polarity or assembly-process suitability.
- Exported nine Gerber layers, two drill files, BOM and **239 CPL placements** into `hardware/out/leds-jlc/`; these outputs remain ignored. The Gerber ZIP is not committed.
- End-to-end rebuild uses the exact KiCad 9.0.9 Docker image digest recorded in `hardware/rebuild-leds-docker.sh`; temporary extracted libraries are removed. Heavy work runs at nice 19.

## Rebuild and remaining checks

Linux, with Docker and the pinned requirements installed into `hardware/.venv`:

```sh
TMPDIR=/mnt/extended_storage/clock-tmp nice -n 19 hardware/rebuild-leds-docker.sh
```

On the Mac, use **KiCad 9.0.9 and its matching libraries**. DRC and exports have already been done here; these commands reproduce them locally:

```sh
cd hardware
python3.12 -m venv .venv
.venv/bin/pip install -r requirements.txt
nice -n 19 .venv/bin/python check_led_power.py
nice -n 19 .venv/bin/python gen_leds.py
./fill_zones.sh leds/leds.kicad_pcb
nice -n 19 /Applications/KiCad/KiCad.app/Contents/MacOS/kicad-cli pcb drc \
  --severity-all -o leds/drc-report.txt leds/leds.kicad_pcb
./jlc.sh leds/leds.kicad_pcb
```

Inspect the board visually on the Mac, particularly U2's exposed pad/paste and thermal vias, the new front-layer return bridges and the power path. Re-running the build may change UUIDs; review any change in DRC categories/counts rather than treating a large textual PCB diff as a geometry change.

After authorization to upload, inspect JLC's placement preview for **D1–D102 pin 1/data direction/paste and selected-part orientation, U1, U2 pin 1 and exposed pad, L1 land pattern, Q1, all diode bands, C114 polarity and connector latches**. The fitter checks pad centres; it cannot prove paste coverage or polarity. U2's supplier footprint exposed pad differs in size from the KiCad pad, so review stencil/paste explicitly. Specify Standard two-sided assembly, rails/fiducials and compatible LED moisture/reflow handling. Check L1 height, U2's passives and plugs against the selected 15 mm rear / 5 mm front Plan B stack.

Before a production order: verify full-white LED revision/current, screen peak load and voltage after D105, all USB power combinations, eFuse startup/short/stall recovery, hot-plug and servo braking waveforms, buck load-step/ripple and U1/U2/L1/jack temperatures in the enclosure. The selected current limit is intentionally conservative; increasing it to accommodate stall current would invalidate J1's protection budget. **M2 and physical/assembly validation remain open.**
