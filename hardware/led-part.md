# Selected LED: OPSCO SK6805-EC20 — C2890036

Approved 2026-12-13 for D1–D102, assembled by JLC with their 100 nF decouplers.
[Part listing](https://jlcpcb.com/partdetail/SK6805-EC20/C2890036) and
[LCSC-linked OPSCO datasheet](https://datasheet.lcsc.com/datasheet/pdf/07c49d22a06f35d4be5cf08c9e5213a0.pdf?productCode=C2890036):
SK6805-EC20-001, Rev A1, 2025-08-25. This replaces Xinglight C5349955 and its
conflicting current documents. JLC's listing showed 11,722 overseas-stock units on
2026-12-13; stock is not reserved. Verify the exact part at ordering.

The selected datasheet specifies **5 mA per channel typical and 0.5 mA logic typical**.
These are not guaranteed maxima. Uncapped 102-pixel white models at 1.581 A. The firmware's
1500 mA ceiling reserves 51 mA for logic, leaving an RGB-byte sum of 73,899. Full white
is consequently **241/255 (94.51% PWM), 1.497 A modeled average including logic**.
Sparse patterns retain full intensity. Bench current/transient, colour and optical checks
remain required; PWM duty is not a guarantee of perceived brightness or peak current.
The controller's two dark onboard LEDs use its separate supply budget.

## Footprint and assembly orientation

Use the **2025 sheet's pin numbering: 1 GND, 2 DIN, 3 VDD, 4 DOUT**. Older OPSCO sheets
number the same physical functions differently; do not substitute their numbers.
The native top view has GND/DOUT at top left/right and DIN/VDD at bottom left/right.
The recommended lands are 0.8 × 0.7 mm with 0.5 mm gaps. Our local footprint turns that
view 90°: lands become 0.7 × 0.8 mm, with centres at x ±0.60, y ±0.65 mm.

| Local corner | Pin | Function |
|---|---|---|
| Top left | 4 | DOUT |
| Bottom left | 1 | GND |
| Bottom right | 2 | DIN |
| Top right | 3 | VDD |

This preserves the existing routing directions and every LED's centre and board rotation.
The fab pin-1 dot and silkscreen tick identify GND. JLC's reference uses square lands
centred at ±0.65 mm; the numbered-pad fit must account for that 0.05 mm difference
and the 270° reference rotation. CPL rotations must come from the fitter, not the old part.
Check D1 and representative LEDs in each rotated group in JLC's placement preview,
including pin 1, data direction, paste and package polarity. The numerical fit alone cannot
prove the supplier's assembly orientation. Follow the selected sheet's MSL4 handling,
and confirm the assembly house's moisture/reflow process (its metadata may differ).
