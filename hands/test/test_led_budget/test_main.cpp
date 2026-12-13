#include <unity.h>
#include "led_budget.h"

using namespace clockled;
void setUp() {}
void tearDown() {}

static uint32_t wireSum(const WireFrame& out) {
  uint32_t sum = 0;
  for (const auto& p : out) sum += uint32_t(p.r) + p.g + p.b;
  return sum;
}
static void withinBudget(const WireFrame& out) {
  TEST_ASSERT_EQUAL_UINT8(0, out[0].r | out[0].g | out[0].b);
  TEST_ASSERT_EQUAL_UINT8(0, out[1].r | out[1].g | out[1].b);
  // Independent current inequality, including the dark-state logic reserve.
  TEST_ASSERT_TRUE(wireSum(out) * 5 + 51 * 255 <= 1500 * 255);
}
static void offAndFullWhite() {
  Frame request{};
  TEST_ASSERT_EQUAL_UINT32(0, wireSum(limitedOutput(request)));
  request.fill({255, 255, 255});
  const auto out = limitedOutput(request);
  withinBudget(out);
  for (std::size_t i = 2; i < out.size(); ++i) {
    TEST_ASSERT_EQUAL_UINT8(241, out[i].r);
    TEST_ASSERT_EQUAL_UINT8(241, out[i].g);
    TEST_ASSERT_EQUAL_UINT8(241, out[i].b);
  }
  // Output limiting must not destroy user colours or compound on repeated output.
  TEST_ASSERT_EQUAL_UINT32(102 * 3 * 255, rgbSum(request));
  TEST_ASSERT_EQUAL_UINT32(wireSum(out), wireSum(limitedOutput(request)));
}
static void sparsePixelsAndMapping() {
  for (std::size_t i = 0; i < kLedCount; ++i) {
    Frame request{};
    request[i] = {255, 127, 63};
    auto out = limitedOutput(request);
    withinBudget(out);
    TEST_ASSERT_EQUAL_UINT8(255, out[i + 2].r);
    TEST_ASSERT_EQUAL_UINT8(127, out[i + 2].g);
    TEST_ASSERT_EQUAL_UINT8(63, out[i + 2].b);
    TEST_ASSERT_EQUAL_UINT32(445, wireSum(out));
  }
}
static Frame frameWithSum(uint32_t sum) {
  Frame request{};
  for (auto& p : request) {
    for (auto* c : {&p.r, &p.g, &p.b}) {
      *c = sum > 255 ? 255 : sum;
      sum -= *c;
    }
  }
  TEST_ASSERT_EQUAL_UINT32(0, sum);
  return request;
}
static void budgetBoundaries() {
  for (uint32_t sum : {73898u, 73899u, 73900u}) {
    const auto request = frameWithSum(sum);
    const auto out = limitedOutput(request);
    withinBudget(out);
    if (sum <= 73899) TEST_ASSERT_EQUAL_UINT32(sum, wireSum(out));
    else TEST_ASSERT_LESS_THAN_UINT32(sum, wireSum(out));
  }
}
static void mixedFramesPreserveScaleAndBudget() {
  uint32_t state = 12345;
  for (int trial = 0; trial < 10000; ++trial) {
    Frame request{};
    for (auto& p : request) {
      for (auto* c : {&p.r, &p.g, &p.b}) {
        state = state * 1664525u + 1013904223u;
        // Alternate broad colours and near-white frames to exercise both paths.
        *c = trial % 2 ? 240 + uint8_t(state >> 28) : uint8_t(state >> 24);
      }
    }
    const auto out = limitedOutput(request);
    withinBudget(out);
    const auto sum = rgbSum(request);
    for (std::size_t i = 0; i < request.size(); ++i) {
      const uint8_t before[] = {request[i].r, request[i].g, request[i].b};
      const uint8_t after[] = {out[i + 2].r, out[i + 2].g, out[i + 2].b};
      for (int c = 0; c < 3; ++c) {
        TEST_ASSERT_TRUE(after[c] <= before[c]);
        if (sum > 73899) {
          // Every colour uses the same rational scale, with <1 byte rounding loss.
          const uint32_t target = uint32_t(before[c]) * 73899;
          TEST_ASSERT_TRUE(uint32_t(after[c]) * sum <= target);
          TEST_ASSERT_TRUE((uint32_t(after[c]) + 1) * sum > target);
        } else TEST_ASSERT_EQUAL_UINT8(before[c], after[c]);
      }
    }
  }
}
int main() {
  UNITY_BEGIN();
  RUN_TEST(offAndFullWhite);
  RUN_TEST(sparsePixelsAndMapping);
  RUN_TEST(budgetBoundaries);
  RUN_TEST(mixedFramesPreserveScaleAndBudget);
  return UNITY_END();
}
