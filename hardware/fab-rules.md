# LED fabrication rules and DRC — 2026-12-13

Target: two copper layers, 1 oz copper, 1.6 mm FR-4, black mask, ENIG, routed outline.
`gen_leds.py` copies `leds-fab.kicad_pro` and `leds-fab.kicad_dru` beside the PCB before filling.
Edit these source profiles, not the generated copies. No DRC exclusions are stored.

The profile uses margins over [JLC's published capabilities](https://jlcpcb.com/capabilities/Capabilities)
(accessed 2026-12-13):

| Check | This profile, mm | Published capability, mm |
|---|---:|---:|
| Track width / absolute copper clearance | 0.127 / 0.127 | 0.10 / 0.10 |
| Normal net clearance / SMD pad spacing | 0.20 / 0.20 | 0.10 / 0.15 |
| Via diameter / drill | 0.50 / 0.30 minimum; actual 0.60 / 0.30 | 0.25 / 0.15 |
| Via annulus | 0.13 | 0.05 minimum |
| Component PTH annulus | 0.20 | 0.20 (0.25 recommended) |
| Via / component hole spacing | 0.20 / 0.45 | 0.20 / 0.45 |
| Hole to unrelated copper | 0.25; component PTH 0.28 | via 0.20; PTH 0.28 |
| Copper to routed edge | 0.50 | 0.20 |
| Mask opening to unrelated copper | 0.09 | 0.09 |
| Silk to pads / text height / text stroke | 0.15 / 1.0 / 0.15 | 0.15 / 1.0 / 0.15 |

Default routing clearance is 0.20 mm; pours use 0.25 mm. Mask openings use pad size;
the 0.20 mm pad spacing also exceeds the 0.13 mm black-mask spacing requirement.
KiCad's text checks do not validate lettering rendered as filled polygons. JLC DFM and
placement review still matter; DRC does not qualify electrical current or temperature.

## Measured release result

KiCad **9.0.9**, Docker image
`kicad/kicad@sha256:e638b79b0321f29395a5b783e94bb9f3c73303e8da15da27b8f5cb4b67a37729`,
including its standard libraries. Host generator: Python 3.12.3 and `requirements.txt`.
Run `nice -n 19 hardware/rebuild-leds-docker.sh` after installing those requirements into
`hardware/.venv`. It fills zones, writes `leds/drc-report.txt`, stops on DRC errors, then
writes Gerbers/drills, BOM, chain CSV and CPL under ignored `hardware/out/leds-jlc/`.
It downloads JLC reference footprints; it does not upload boards or place orders.
The script removes its temporary library extraction automatically.

Result: **0 errors, 0 unconnected pads, 106 warnings, 0 exclusions**. All warnings are
`lib_footprint_mismatch`, retained visibly in the report:

- **C1–C102:** intentional removal of the stock capacitor's silkscreen, to keep the front
  optically clean. Copper pads remain the library geometry.
- **D103–D105:** mirrored fab-line coordinates round to four decimals in the generator.
  Comparing placed library geometry found roughly 0.00002 mm differences, with identical pads.
- **C114:** the same coordinate rounding affects silk lines by at most about 0.00005 mm;
  pad centres differ by 0.000001 mm after rotation. Pad dimensions and shapes match.

These are accepted cosmetic library differences, not suppressed electrical violations.
The first fill exposed disconnected ground pockets at R2 and the eFuse divider/input bypass.
Explicit front-layer return bridges and four additional ground vias now connect them.
No clearance, short, courtyard, mask, drill, edge or unconnected error remains.

There is no schematic, so ERC and schematic parity cannot be run. `check_led_power.py`
checks source pin assignments and numerical budgets; the filled-board DRC checks physical
connectivity. This is not a substitute for a schematic or bench qualification.
