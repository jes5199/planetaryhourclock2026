#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace clockled {

constexpr std::size_t kLedCount = 102;
constexpr std::size_t kOnboardCount = 2;
constexpr uint32_t kLedCurrentLimitMa = 1500;
// OPSCO SK6805-EC20-001 Rev A1, 2025-08-25: 5 mA/channel typical,
// plus 0.5 mA logic per external LED. Datasheet link: hardware/led-part.md.
// These are typical figures, not guaranteed maxima; bench validation is required.
constexpr uint32_t kChannelCurrentMa = 5;
constexpr uint32_t kLogicReserveMa = kLedCount / 2;  // 51 mA, even when dark
static_assert(kLedCurrentLimitMa > kLogicReserveMa, "No LED current budget");
constexpr uint32_t kRgbSumLimit =
    (kLedCurrentLimitMa - kLogicReserveMa) * 255 / kChannelCurrentMa;

struct Rgb {
  uint8_t r = 0, g = 0, b = 0;
};
// Logical order is hardware/leds/led-chain.csv: rim 0..83 (dayRingLed),
// star points 84..90, corners 91..97, compass 98..101. D1 is logical 0.
using Frame = std::array<Rgb, kLedCount>;
using WireFrame = std::array<Rgb, kOnboardCount + kLedCount>;

inline uint32_t rgbSum(const Frame& frame) {
  uint32_t sum = 0;
  for (const auto& p : frame) sum += uint32_t(p.r) + p.g + p.b;
  return sum;
}

// Final-output conversion: preserve the requested frame, apply ONE proportional
// scale to all RGB channels, round down, and prepend two permanently dark LEDs.
// No brightness/gamma transform may be applied after this function.
inline WireFrame limitedOutput(const Frame& requested) {
  WireFrame out{};
  const uint32_t sum = rgbSum(requested);
  const auto scale = [sum](uint8_t v) -> uint8_t {
    return sum > kRgbSumLimit ? uint32_t(v) * kRgbSumLimit / sum : v;
  };
  for (std::size_t i = 0; i < kLedCount; ++i) {
    const auto& p = requested[i];
    out[i + kOnboardCount] = {scale(p.r), scale(p.g), scale(p.b)};
  }
  return out;
}

}  // namespace clockled
