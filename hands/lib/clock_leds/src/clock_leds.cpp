#include "clock_leds.h"
#include <Adafruit_NeoPixel.h>

namespace clockled {
namespace {
constexpr int kDataPin = 23;
Adafruit_NeoPixel strip(kOnboardCount + kLedCount, kDataPin, NEO_GRB + NEO_KHZ800);
Frame requested{};
bool ready = false;

bool output() {
  if (!ready) return false;
  const auto frame = limitedOutput(requested);
  for (std::size_t i = 0; i < frame.size(); ++i) {
    const auto& p = frame[i];
    strip.setPixelColor(i, p.r, p.g, p.b);
  }
  strip.show();  // The only hardware write; no transform after the limiter.
  return true;
}
}  // namespace

bool begin() {
  ready = strip.numPixels() == kOnboardCount + kLedCount && strip.getPixels();
  if (ready) strip.begin();
  requested = {};
  return output();
}

bool fill(Rgb colour) {
  requested.fill(colour);
  return output();
}

bool setPixel(std::size_t index, Rgb colour) {
  if (index >= kLedCount) return false;
  requested[index] = colour;
  return output();
}
}  // namespace clockled
