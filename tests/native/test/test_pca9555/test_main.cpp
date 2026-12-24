// PCA9555 / TCA9555 driver against the data sheet's command bytes: 0/1 input, 2/3 output, 4/5 polarity
// inversion, 6/7 configuration; a pair is written or read port 0 first.
#include <unity.h>
#include <verino.h>
#include <verino_native.h>
#include <string>
namespace native = vr::native;
void setUp() { native::reset(); native::log_quiet(true); }
void tearDown() {}
static std::string cat(const char* a, const char* b) { return std::string(a) + b; }
#include <pca9555.h>
vr::I2c bus{{0, 21, 22}};
static const char* kBegin = "W 24 02 00 00\nW 24 04 00 00\nW 24 06 FF FF\n";

static void test_modes_outputs_and_reads() {
  Pca9555 io{bus, 0x24};
  native::script_load(cat(kBegin, "W 24 06 FE FF\nW 24 02 01 00\nR 24 00 > 01 7F\n").c_str());
  TEST_ASSERT_TRUE(io.begin());
  TEST_ASSERT_TRUE(io.mode(0, Pca9555::Mode::Output));
  TEST_ASSERT_TRUE(io.write(0, true));
  TEST_ASSERT_FALSE(*io.read(15));
  TEST_ASSERT_FALSE(io.mode(16, Pca9555::Mode::Output));
  TEST_ASSERT_TRUE_MESSAGE(native::script_done(), native::script_error());
}
static void test_missing_chip_fails_by_name() {
  Pca9555 io{bus};
  native::script_load("W 20 02 00 00 = nack\n");
  TEST_ASSERT_FALSE(vr::begin(io));
  TEST_ASSERT_EQUAL_STRING("[I] VR_SELFTEST PCA9555 FAIL\n[E] PCA9555 failed to start\n", native::log_text());
}
static void test_set_up_again_after_a_loss() {
  Pca9555 io{bus, 0x24};
  native::script_load(cat(kBegin, "W 24 06 FE FF\nR 24 00 > ?2 = nack\nW 24 02 01 00 = nack\n"
                                  "W 24 02 01 00\nW 24 04 00 00\nW 24 06 FE FF\nR 24 00 > 01 00\n").c_str());
  TEST_ASSERT_TRUE(io.begin());
  TEST_ASSERT_TRUE(io.mode(0, Pca9555::Mode::Output));
  TEST_ASSERT_FALSE(io.read_port().has_value());
  TEST_ASSERT_FALSE(io.write(0, true));       // kept
  TEST_ASSERT_TRUE(*io.read(0));
  TEST_ASSERT_TRUE_MESSAGE(native::script_done(), native::script_error());
}
int main() {
  UNITY_BEGIN();
  RUN_TEST(test_set_up_again_after_a_loss);
  RUN_TEST(test_modes_outputs_and_reads); RUN_TEST(test_missing_chip_fails_by_name);
  return UNITY_END();
}
