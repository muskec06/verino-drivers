// SX1262 driver against an independent model (tests/models/sx1262.py), SPI replay. BUSY is pin 4, DIO1 pin 6, NRESET pin 7.
#include <unity.h>
#include <verino.h>
#include <verino_native.h>
#include <string.h>
namespace native = vr::native;
void setUp() { native::reset(); native::log_quiet(true); }
void tearDown() {}
#include <sx1262.h>
#include "expected.h"
vr::Spi spi{{2, 18, 23, 19}};

static void done() { TEST_ASSERT_TRUE_MESSAGE(native::script_done(), native::script_error()); }
static void dio1(bool level) { native::drive(6, level); }
static void test_send() {
  Sx1262 r{spi, 5, 4, 6, 7};
  native::script_load(kSend);
  TEST_ASSERT_TRUE(r.begin());
  TEST_ASSERT_TRUE(native::pin_level(7));
  TEST_ASSERT_TRUE(r.start_send("T 21.5", 6));
  TEST_ASSERT_FALSE(r.sent());
  dio1(true);
  TEST_ASSERT_TRUE(r.sent());
  done();
}
static void test_the_longest_packet() {
  Sx1262 r{spi, 5, 4, 6};
  uint8_t b[256];
  for (size_t i = 0; i < sizeof b; ++i) b[i] = uint8_t(i);
  native::script_load(kLongest);
  TEST_ASSERT_TRUE(r.begin());
  TEST_ASSERT_FALSE(r.send(b, 256));
  TEST_ASSERT_FALSE(r.send(b, 0));
  dio1(true);
  TEST_ASSERT_TRUE(r.send(b, 255));
  done();
}
static void test_other_settings() {
  Sx1262::Config far;
  far.hz = 915000000; far.sf = 12; far.cr = 8; far.dbm = 22; far.preamble = 12; far.public_network = true;
  Sx1262 a{spi, 5, 4, 6, 7, far};
  native::script_load(kFar);
  TEST_ASSERT_TRUE(a.begin());
  done();
  Sx1262::Config wide;
  wide.hz = 433920000; wide.sf = 5; wide.bw = Sx1262::Bandwidth::khz500; wide.dbm = -9; wide.tcxo = Sx1262::Tcxo::v1_8;
  Sx1262 b{spi, 5, 4, 6, 7, wide};
  native::script_load(kWide);
  TEST_ASSERT_TRUE(b.begin());
  done();
  far.sf = 13;
  Sx1262 c{spi, 5, 4, 6, 7, far};
  TEST_ASSERT_FALSE(c.begin());
}
static void test_time_on_air() {
  for (const auto& k : kAir) {
    Sx1262::Config c;
    c.sf = k.sf; c.bw = Sx1262::Bandwidth(k.bw); c.cr = k.cr;
    TEST_ASSERT_EQUAL_UINT32(k.us, Sx1262(spi, 5, 4, 6, 7, c).air_time_us(k.n));
  }
}
static void test_receive_a_damaged_packet_and_a_long_one() {
  Sx1262 r{spi, 5, 4, 6, 7};
  char b[8] = {};
  native::script_load(kReceive);
  TEST_ASSERT_TRUE(r.begin());
  TEST_ASSERT_FALSE(r.receive(b, 8).has_value());   // not listening
  TEST_ASSERT_TRUE(r.listen());
  TEST_ASSERT_FALSE(r.receive(b, 8).has_value());
  dio1(true);
  const auto p = r.receive(b, 7);
  TEST_ASSERT_TRUE(p.has_value());
  TEST_ASSERT_EQUAL_STRING("LED on", b);
  TEST_ASSERT_EQUAL_INT(6, p->size);
  TEST_ASSERT_EQUAL_INT(-97, p->rssi_dbm);
  TEST_ASSERT_EQUAL_FLOAT(-5.25f, p->snr_db);
  TEST_ASSERT_FALSE(r.receive(b, 7).has_value());
  TEST_ASSERT_EQUAL_UINT32(1, r.crc_errors());
  const auto q = r.receive(b, 4);
  TEST_ASSERT_TRUE(q.has_value());
  TEST_ASSERT_EQUAL_INT(4, q->size);
  TEST_ASSERT_EQUAL_MEMORY("0123on", b, 6);
  done();
}
static void test_it_listens_again_after_an_answer() {
  Sx1262 r{spi, 5, 4, 6, 7};
  char b[8] = {};
  native::script_load(kAnswer);
  TEST_ASSERT_TRUE(r.begin());
  TEST_ASSERT_TRUE(r.listen());
  dio1(true);
  TEST_ASSERT_TRUE(r.receive(b, 7).has_value());
  TEST_ASSERT_TRUE(r.send("pong"));
  done();
}
static void test_sleep_and_wake() {
  Sx1262 r{spi, 5, 4, 6, 7};
  native::script_load(kSleep);
  TEST_ASSERT_TRUE(r.begin());
  TEST_ASSERT_TRUE(r.sleep());
  TEST_ASSERT_TRUE(r.listen());
  done();
}
static void test_a_packet_that_never_ends() {
  Sx1262 r{spi, 5, 4, 6, 7};
  native::script_load(kSilent);
  TEST_ASSERT_TRUE(r.begin());
  const uint32_t t0 = vr::millis();
  TEST_ASSERT_FALSE(r.send("x"));
  TEST_ASSERT_UINT32_WITHIN(2, r.air_time_us(1) / 1000 + 21, vr::millis() - t0);
  dio1(true);
  TEST_ASSERT_TRUE(r.send("x"));             // begins again by itself
  done();
}
static void test_a_radio_that_lost_its_power() {
  Sx1262 r{spi, 5, 4, 6, 7};
  native::script_load(kLost);
  TEST_ASSERT_TRUE(r.begin());
  TEST_ASSERT_FALSE(r.listening());
  TEST_ASSERT_TRUE(r.listen());
  TEST_ASSERT_TRUE(r.listening());
  TEST_ASSERT_FALSE(r.listening());          // in standby: it started anew
  TEST_ASSERT_TRUE(r.listen());
  done();
}
static void test_no_radio() {
  Sx1262 r{spi, 5, 4, 6, 7};
  native::script_load(kNobody);
  TEST_ASSERT_FALSE(vr::begin(r));
  TEST_ASSERT_EQUAL_STRING("[I] VR_SELFTEST SX1262 FAIL\n[E] SX1262 failed to start\n", native::log_text());
  done();
  native::script_load(kNoClock);             // a TCXO that nobody told the driver about
  TEST_ASSERT_FALSE(r.begin());
  done();
  native::drive(4, true);                    // BUSY stays high
  native::script_load(kSend);
  const uint32_t t0 = vr::millis();
  TEST_ASSERT_FALSE(r.begin());
  TEST_ASSERT_UINT32_WITHIN(2, 11, vr::millis() - t0);
}
int main() {
  UNITY_BEGIN();
  RUN_TEST(test_send); RUN_TEST(test_the_longest_packet); RUN_TEST(test_other_settings); RUN_TEST(test_time_on_air);
  RUN_TEST(test_receive_a_damaged_packet_and_a_long_one); RUN_TEST(test_it_listens_again_after_an_answer); RUN_TEST(test_sleep_and_wake);
  RUN_TEST(test_a_packet_that_never_ends); RUN_TEST(test_a_radio_that_lost_its_power); RUN_TEST(test_no_radio);
  return UNITY_END();
}
