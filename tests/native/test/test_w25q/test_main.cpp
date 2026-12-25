// W25Q driver against an independent model (tests/models/w25q.py), SPI replay.
#include <unity.h>
#include <verino.h>
#include <verino_native.h>
#include <string.h>
namespace native = vr::native;
void setUp() { native::reset(); native::log_quiet(true); }
void tearDown() {}
#include <w25q.h>
#include "expected.h"
vr::Spi spi{{2, 18, 23, 19}};

static void done() { TEST_ASSERT_TRUE_MESSAGE(native::script_done(), native::script_error()); }
static void test_write_splits_at_the_page_and_reads_back() {
  W25q f{spi, 5};
  native::script_load(kPages);
  TEST_ASSERT_TRUE(f.begin());
  TEST_ASSERT_EQUAL_UINT32(4u << 20, f.size());
  TEST_ASSERT_TRUE(f.write(0x0123F0, kData, sizeof kData));
  uint8_t back[sizeof kData] = {};
  TEST_ASSERT_TRUE(f.read(0x0123F0, back, sizeof back));
  TEST_ASSERT_EQUAL_MEMORY(kData, back, sizeof back);
  done();
}
static void test_erase_uses_a_block_where_it_fits() {
  W25q f{spi, 5};
  native::script_load(kErase);
  TEST_ASSERT_TRUE(f.begin());
  TEST_ASSERT_TRUE(f.erase(0x00F000, 4096 + 65536 + 4096));
  done();
}
static void test_erase_all_and_the_quad_variant() {
  W25q f{spi, 5};
  native::script_load(kEraseAll);
  TEST_ASSERT_TRUE(f.begin());
  TEST_ASSERT_EQUAL_UINT32(16u << 20, f.size());
  TEST_ASSERT_TRUE(f.erase_all());
  done();
}
static void test_limits() {
  W25q f{spi, 5};
  uint8_t b[4] = {};
  native::script_load(kFloating);
  TEST_ASSERT_FALSE(f.read(0, b, 4));       // no part yet: it looks for one
  TEST_ASSERT_EQUAL_UINT32(0, f.size());
  native::script_load("S 05 AB\nS 05 9F > EF 40 16\nS 05 05 > 00\nS 05 03 00 00 00 > 01 02 03 04\n");
  TEST_ASSERT_TRUE(f.read(0, b, 4));        // plugged in late
  TEST_ASSERT_FALSE(f.read((4u << 20) - 3, b, 4));
  TEST_ASSERT_FALSE(f.write(4u << 20, b, 1));
  TEST_ASSERT_FALSE(f.erase(1, 4096));
  TEST_ASSERT_FALSE(f.erase(0, 100));
  done();
}
static void test_not_write_enabled() {
  W25q f{spi, 5};
  native::script_load(kNotEnabled);
  TEST_ASSERT_TRUE(f.begin());
  TEST_ASSERT_FALSE(f.write(0, uint8_t(1)));
  done();
}
static void test_a_page_that_never_ends() {
  W25q f{spi, 5};
  native::script_load(kStuck);
  TEST_ASSERT_TRUE(f.begin());
  const uint32_t t0 = vr::millis();
  TEST_ASSERT_FALSE(f.write(0, uint8_t(0x55)));
  TEST_ASSERT_UINT32_WITHIN(1, 5, vr::millis() - t0);
}
static void test_gone() {
  W25q f{spi, 5};
  native::script_load(kGone);
  TEST_ASSERT_TRUE(f.begin());
  uint8_t b = 0;
  TEST_ASSERT_FALSE(f.read(0, &b, 1));
  TEST_ASSERT_FALSE(f.write(0, b));
  done();
}
static void test_wrong_parts() {
  W25q f{spi, 5};
  native::script_load(kTooLarge);
  TEST_ASSERT_FALSE(f.begin());
  native::script_load(kFloating);
  TEST_ASSERT_FALSE(vr::begin(f));
  TEST_ASSERT_EQUAL_STRING("[I] VR_SELFTEST W25Q FAIL\n[E] W25Q failed to start\n", native::log_text());
}
int main() {
  UNITY_BEGIN();
  RUN_TEST(test_write_splits_at_the_page_and_reads_back); RUN_TEST(test_erase_uses_a_block_where_it_fits);
  RUN_TEST(test_erase_all_and_the_quad_variant); RUN_TEST(test_limits); RUN_TEST(test_not_write_enabled);
  RUN_TEST(test_a_page_that_never_ends); RUN_TEST(test_gone); RUN_TEST(test_wrong_parts);
  return UNITY_END();
}
