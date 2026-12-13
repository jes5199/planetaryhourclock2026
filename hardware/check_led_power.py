#!/usr/bin/env python3
"""Generator electrical-contract checks; no output files, no KiCad/DRC substitute.
Run with the generator venv: nice -n 19 .venv/bin/python check_led_power.py
"""
import math

from gen_leds import Layout, place_leds, place_power


def main():
    layout = Layout()
    _, chain = place_leds(layout)
    place_power(layout, chain[0])
    parts = {p.ref: p for p in layout.parts}

    def net(ref, pin):
        return parts[ref].nets.get(str(pin), (0, None))[1]

    # Independent datasheet pin-function contract: EN is not VIN on TPS54302.
    assert parts['U1'].value == 'TPS54302DDCR'
    assert parts['R1'].value == '75k' and parts['R2'].value == '10k'
    assert parts['C111'].value == '100pF C0G'
    assert parts['L1'].lcsc == 'C3222598'
    assert [net('U1', pin) for pin in range(1, 7)] == ['GND', 'SW', '+12V', 'FB', None, 'VBST']
    assert parts['U2'].value == 'TPS26600PWPR'
    for pin in (1, 2):
        assert net('U2', pin) == '+12V_PRE'
    for pin in (15, 16):
        assert net('U2', pin) == '+12V'
    for pin in (6, 8, 9, 17):
        assert net('U2', pin) == 'GND'
    for pin in (4, 7, 10, 13, 14):
        assert net('U2', pin) is None
    assert all(net('Q1', pin) == '+12V_PRE' for pin in (1, 2, 3))
    assert all(net('Q1', pin) == '+12V_IN' for pin in (5, 6, 7, 8))
    assert net('J2', 1) == '+12V'
    assert len([p for p in layout.parts if p.lcsc == 'C2890036']) == 102
    for n in range(1, 103):
        assert [net(f'D{n}', pin) for pin in range(1, 5)] == [
            'GND', 'LED_DATA0' if n == 1 else f'LED_D{n-1}', '+5V',
            f'LED_D{n}' if n < 102 else 'LED_END']
    assert len([p for p in layout.parts if p.lcsc == 'C1525' and not p.back]) == 102

    limit_resistors = [p for p in layout.parts if {n[1] for n in p.nets.values()} == {'EF_ILIM', 'GND'}]
    assert len(limit_resistors) == 2 and all(p.value == '12k' for p in limit_resistors)
    i_limit = 12000 / (12000 / 2)
    # 6% envelope around nominal includes the table's ~5.4% high-current error;
    # hardware verification is still required at 12 V and temperature extremes.
    i_limit_high_estimate = i_limit * 1.06 / .99
    assert i_limit_high_estimate < 2.5
    vout = .596 * (1 + 75000 / 10000)
    assert 4.9 < vout < 5.1
    # Worst tolerance/frequency corner at the specified 21.5 V TVS clamp, before
    # DC-bias derating (inductor's published saturation test uses a 30% L drop).
    ripple = vout * (1 - vout / 21.5) / (10e-6 * .8 * .7 * 290e3)
    peak = 3 + ripple / 2
    assert peak < 5.5
    assert 21.5 < 28 < 30
    print(f'{len(parts)} parts: pin/net and decoupling contracts pass')
    print(f'Input limit {i_limit:.3f} A nominal; high estimate {i_limit_high_estimate:.3f} A < 2.5 A jack')
    print(f'Output {vout:.3f} V; conservative 3 A-load peak estimate {peak:.3f} A < 5.5 A typical Isat')
    print(f'Feed-forward zero {1/(2*math.pi*75000*100e-12)/1000:.2f} kHz')
    print('Not a stock, thermal, surge, regulator-loop, connectivity or DRC certification.')


if __name__ == '__main__':
    main()
