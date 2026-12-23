// XPT2046 driver against an independent model (tests/models/xpt2046.py).
#include <unity.h>
#include <verino.h>
#include <verino_native.h>
namespace native = vr::native;
void setUp() { native::reset(); native::log_quiet(true); }
void tearDown() {}
#define DONE() TEST_ASSERT_TRUE_MESSAGE(native::script_done(), native::script_error())
#include <xpt2046.h>
#include "expected.h"
vr::Spi spi{{2, 18, 23, 19}};

static void begins(const char* script, bool want) {
  Xpt2046 t{spi, 5};
  native::script_load(script);
  TEST_ASSERT_EQUAL(want, t.begin());
  DONE();
}
static void test_begin() {
  begins(kBegin, true);
  begins(kBeginTouched, true);
}
static void test_a_dead_bus_fails() {
  begins(kDeadLow, false);
  begins(kDeadHigh, false);
}
static void test_touch() {
  Xpt2046 t{spi, 5};
  native::script_load(kTouch);
  const auto p = t.read();
  DONE();
  TEST_ASSERT_TRUE(p.has_value());
  TEST_ASSERT_EQUAL(kX, p->raw.x);
  TEST_ASSERT_EQUAL(kY, p->raw.y);
  TEST_ASSERT_EQUAL(kX, p->x);
  TEST_ASSERT_EQUAL(kY, p->y);
  TEST_ASSERT_INT_WITHIN(1, kOhm, p->ohm);
}
static void test_no_touch() {
  for (const char* script : {kNone, kLifted, kLight}) {
    Xpt2046 t{spi, 5};
    native::script_load(script);
    TEST_ASSERT_FALSE(t.read().has_value());
    DONE();
  }
}
static void test_penirq_answers_without_the_bus() {
  vr::Pin irq{4, vr::InputPullup};
  irq.begin();
  Xpt2046 t{spi, 5, &irq};
  native::script_load("");
  native::drive(4, true);
  TEST_ASSERT_FALSE(t.pressed());
  native::drive(4, false);
  TEST_ASSERT_TRUE(t.pressed());
}
// A panel whose plates are swapped and one of them upside down: screen x = (3800 - raw.y) / 15, y = (raw.x - 300) / 11.
static void test_calibration() {
  const Xpt2046::Raw raw[3] = {{520, 3500}, {520, 800}, {3270, 2000}};
  const Xpt2046::Point screen[3] = {{20, 20}, {200, 20}, {120, 270}};
  const auto c = Xpt2046::Calibration::from(raw, screen);
  TEST_ASSERT_TRUE(c.has_value());
  const auto p = c->map({1950, 1550});
  TEST_ASSERT_EQUAL(150, p.x);
  TEST_ASSERT_EQUAL(150, p.y);
  Xpt2046 t{spi, 5};
  t.calibrate(*c);
  native::script_load(kTouch);
  const auto at = t.read();
  TEST_ASSERT_TRUE(at.has_value());
  TEST_ASSERT_INT_WITHIN(1, (3800 - kY) / 15, at->x);
  TEST_ASSERT_INT_WITHIN(1, (kX - 300) / 11, at->y);
  TEST_ASSERT_EQUAL(kX, at->raw.x);
}
static void test_points_on_a_line_do_not_calibrate() {
  const Xpt2046::Point screen[3] = {{0, 0}, {100, 100}, {200, 200}};
  const Xpt2046::Raw line[3] = {{500, 500}, {1500, 1500}, {2500, 2500}}, same[3] = {};
  TEST_ASSERT_FALSE(Xpt2046::Calibration::from(line, screen).has_value());
  TEST_ASSERT_FALSE(Xpt2046::Calibration::from(same, screen).has_value());
}
int main() {
  UNITY_BEGIN();
  RUN_TEST(test_begin); RUN_TEST(test_a_dead_bus_fails); RUN_TEST(test_touch); RUN_TEST(test_no_touch);
  RUN_TEST(test_penirq_answers_without_the_bus); RUN_TEST(test_calibration); RUN_TEST(test_points_on_a_line_do_not_calibrate);
  return UNITY_END();
}
