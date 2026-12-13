#pragma once
#include "led_budget.h"

namespace clockled {
// GPIO23 -> two onboard LEDs -> H1 LED-out -> LED-board J4 -> D1..D102.
// begin sends all-off. All later writes use the same final-output budget limiter.
bool begin();
bool fill(Rgb colour);
bool setPixel(std::size_t index, Rgb colour);
}  // namespace clockled
