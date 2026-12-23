// MFRC522 driver against an independent model (tests/models/mfrc522.py).
#include <unity.h>
#include <verino.h>
#include <verino_native.h>
#include <string>
namespace native = vr::native;
void setUp() { native::reset(); native::log_quiet(true); }
void tearDown() {}
#define DONE() TEST_ASSERT_TRUE_MESSAGE(native::script_done(), native::script_error())
#include <mfrc522.h>
#include "expected.h"
vr::Spi spi{{2, 18, 23, 19}};
using Result = Mfrc522::Result;

static void check(const char* script, Mfrc522::Find find, const char* uid, uint16_t atqa, uint8_t sak) {
  Mfrc522 r{spi, 5};
  native::script_load(script);
  const auto c = r.read(find);
  DONE();
  TEST_ASSERT_TRUE(c.has_value());
  char hex[21];
  TEST_ASSERT_EQUAL_STRING(uid, c->hex(hex));
  TEST_ASSERT_EQUAL_HEX16(atqa, c->atqa);
  TEST_ASSERT_EQUAL_HEX8(sak, c->sak);
  TEST_ASSERT_TRUE(r.result() == Result::Ok);
}
static void fails(const char* script, Result want) {
  Mfrc522 r{spi, 5};
  native::script_load(script);
  TEST_ASSERT_FALSE(r.read().has_value());
  DONE();
  TEST_ASSERT_TRUE(r.result() == want);
}
static void test_begin_waits_for_the_field() {
  Mfrc522 r{spi, 5};
  native::script_load(kBegin);
  TEST_ASSERT_TRUE(r.begin());
  TEST_ASSERT_GREATER_OR_EQUAL_UINT32(5, vr::millis());
  DONE();
}
static void test_no_chip_fails_by_name() {
  Mfrc522 r{spi, 5};
  native::script_load(kNoChip);
  TEST_ASSERT_FALSE(vr::begin(r));
  TEST_ASSERT_EQUAL_STRING("[I] VR_SELFTEST MFRC522 FAIL\n[E] MFRC522 failed to start\n", native::log_text());
}
static void test_four_bytes() { check(kFour, Mfrc522::Find::Any, "04A1B2C3", 0x0004, 0x08); }
static void test_seven_bytes_new() { check(kSeven, Mfrc522::Find::New, "04112233445566", 0x0044, 0x00); }
static void test_ten_bytes() { check(kTen, Mfrc522::Find::Any, "20212223242526272829", 0x0084, 0x20); }
static void test_no_card() { fails(kNone, Result::NoCard); }
static void test_two_cards() { fails(kTwoCards, Result::Collision); }
static void test_damaged_answers() {
  fails(kParity, Result::Error);
  fails(kBcc, Result::Error);
  fails(kCrc, Result::Error);
}
static void test_cards_compare_by_uid() {
  Mfrc522::Card a, b;
  a.size = b.size = 4;
  a.sak = 8;
  TEST_ASSERT_TRUE(a == b);
  b.uid[3] = 1;
  TEST_ASSERT_TRUE(a != b);
}
int main() {
  UNITY_BEGIN();
  RUN_TEST(test_begin_waits_for_the_field); RUN_TEST(test_no_chip_fails_by_name);
  RUN_TEST(test_four_bytes); RUN_TEST(test_seven_bytes_new); RUN_TEST(test_ten_bytes);
  RUN_TEST(test_no_card); RUN_TEST(test_two_cards); RUN_TEST(test_damaged_answers); RUN_TEST(test_cards_compare_by_uid);
  return UNITY_END();
}
