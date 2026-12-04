// Key matrix (membrane keypad) for Verino: 4 rows and 4 columns (keys "123A456B789C*0#D") or 4 rows and 3 columns
// ("123456789*0#"). A held key joins its row and column: the driver drives one row low at a time (the others high)
// and reads the columns with the pins' pull-ups, so a column that reads low names the key. No resistors or diodes
// are needed; with two keys held in one column and a third in a row, a fourth can seem held (ghosting).
#pragma once
#include <verino.h>

class KeypadScan {
 public:
  static constexpr const char* kName = "keypad";
  bool begin();
  char scan();   // the first held key in row order, or 0
  char read();   // a key that went down since the last call (held 20 ms and steady), or 0; call it often

 protected:
  KeypadScan(vr::Pin* rows, vr::Pin* cols, uint8_t ncols, const char* keys)
      : rows_(rows), cols_(cols), ncols_(ncols), keys_(keys) {}

 private:
  vr::Pin* rows_;
  vr::Pin* cols_;
  uint8_t ncols_;
  const char* keys_;
  char last_ = 0, seen_ = 0;
  uint32_t seen_at_ = 0;
};

class Keypad4x4 : public KeypadScan {
 public:
  Keypad4x4(vr::PinId r1, vr::PinId r2, vr::PinId r3, vr::PinId r4, vr::PinId c1, vr::PinId c2, vr::PinId c3,
            vr::PinId c4, const char* keys = "123A456B789C*0#D")
      : KeypadScan(rows_, cols_, 4, keys),
        rows_{{r1, vr::Output}, {r2, vr::Output}, {r3, vr::Output}, {r4, vr::Output}},
        cols_{{c1, vr::InputPullup}, {c2, vr::InputPullup}, {c3, vr::InputPullup}, {c4, vr::InputPullup}} {}

 private:
  vr::Pin rows_[4];
  vr::Pin cols_[4];
};

class Keypad4x3 : public KeypadScan {
 public:
  Keypad4x3(vr::PinId r1, vr::PinId r2, vr::PinId r3, vr::PinId r4, vr::PinId c1, vr::PinId c2, vr::PinId c3,
            const char* keys = "123456789*0#")
      : KeypadScan(rows_, cols_, 3, keys),
        rows_{{r1, vr::Output}, {r2, vr::Output}, {r3, vr::Output}, {r4, vr::Output}},
        cols_{{c1, vr::InputPullup}, {c2, vr::InputPullup}, {c3, vr::InputPullup}} {}

 private:
  vr::Pin rows_[4];
  vr::Pin cols_[3];
};
