#include "keypad.h"

// The rows and columns are members of the derived class, which the base reaches through pointers set in its
// constructor: they are constructed after the base, but nothing reads them before begin().
static constexpr uint32_t kSettleUs = 10;     // a driven row through the matrix and the pull-up: a few us suffice
static constexpr uint32_t kDebounceMs = 20;   // contact bounce of membrane keys lasts a few ms

bool KeypadScan::begin() {
  for (int r = 0; r < 4; ++r)
    if (rows_[r].begin() != vr::Err::Ok) return false;
  for (int c = 0; c < ncols_; ++c)
    if (cols_[c].begin() != vr::Err::Ok) return false;
  for (int r = 0; r < 4; ++r) rows_[r].high();
  return true;
}

char KeypadScan::scan() {
  char hit = 0;
  for (int r = 0; r < 4 && !hit; ++r) {
    for (int i = 0; i < 4; ++i) rows_[i].write(i != r);
    vr::delay_us(kSettleUs);
    for (int c = 0; c < ncols_ && !hit; ++c)
      if (!cols_[c].read()) hit = keys_[r * ncols_ + c];
  }
  for (int r = 0; r < 4; ++r) rows_[r].high();
  return hit;
}

char KeypadScan::read() {
  const char k = scan();
  const uint32_t now = vr::millis();
  if (k != seen_) {   // a change starts the steady time again
    seen_ = k;
    seen_at_ = now;
    return 0;
  }
  if (k == last_ || now - seen_at_ < kDebounceMs) return 0;
  last_ = k;
  return k;   // 0 when the key was let go (not reported)
}
