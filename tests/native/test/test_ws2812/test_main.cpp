// WS2812 driver on the native backend: the frame on the wire (GRB order, brightness, length).
#include <unity.h>
#include <verino.h>
#include <verino_native.h>
#include <ws2812.h>

void setUp() { vr::native::log_quiet(true); }
void tearDown() {}

static void test_frame_is_grb_and_cleared_at_begin() {
  Ws2812<3> s{10};
  TEST_ASSERT_TRUE(s.begin());
  size_t n = 0;
  const uint8_t* f = ws2812_native_frame(10, &n);
  TEST_ASSERT_EQUAL(9, int(n));
  for (size_t i = 0; i < n; ++i) TEST_ASSERT_EQUAL_UINT8(0, f[i]);   // all off after begin()
  s.set(0, {255, 0, 0});
  s.set(1, {0, 255, 0});
  s.set(2, {1, 2, 3});
  s.set(7, {9, 9, 9});   // out of range: ignored
  TEST_ASSERT_TRUE(s.show());
  f = ws2812_native_frame(10, &n);
  const uint8_t want[] = {0, 255, 0, 255, 0, 0, 2, 1, 3};
  TEST_ASSERT_EQUAL_UINT8_ARRAY(want, f, 9);
}

static void test_rgb_order_and_brightness() {
  Ws2812<1> s{11, Ws2812<1>::RGB};
  s.begin();
  s.fill({200, 100, 50});
  s.brightness(128);
  s.show();
  const uint8_t* f = ws2812_native_frame(11, nullptr);
  const uint8_t want[] = {100, 50, 25};   // rounded v * 128 / 255
  TEST_ASSERT_EQUAL_UINT8_ARRAY(want, f, 3);
  TEST_ASSERT_EQUAL_UINT8(200, s.get(0).r);   // the colour itself is kept
}

static void test_selftest_line() {
  Ws2812<1> s{12};
  TEST_ASSERT_TRUE(vr::begin(s));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_frame_is_grb_and_cleared_at_begin);
  RUN_TEST(test_rgb_order_and_brightness);
  RUN_TEST(test_selftest_line);
  return UNITY_END();
}
