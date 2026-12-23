// DRV8830 DC motor driver (one brushed motor, 1 A) on I2C for Verino, written from the TI data sheet (SLVSAB2G). The chip
// regulates the voltage on the motor, so the speed stays the same while a battery empties. The current limit is set by
// the board's sense resistor: 0.2 V / R.
#pragma once
#include <verino.h>

class Drv8830 {
 public:
  static constexpr const char* kName = "DRV8830";
  static constexpr int kMinMv = 482, kMaxMv = 5060;   // table 1: VSET 06h and 3Fh
  struct Faults {
    bool current;        // the current limit lasted 275 ms: a stalled motor; the bridge still drives it
    bool short_circuit;  // overcurrent: the bridge is off until clear_faults()
    bool hot;            // thermal shutdown: the bridge is off until it cools
    bool undervoltage;   // supply below about 2.5 V: the bridge is off until it is back
    bool any() const { return current || short_circuit || hot || undervoltage; }
  };

  // addr: 0x60..0x68, chosen by the A1 and A0 pins (low, open, high each).
  explicit Drv8830(vr::I2c& bus, uint8_t addr = 0x60) : dev_(bus, addr) {}
  bool begin();                           // lets the motor coast, clears old faults
  // Millivolts on the motor, negative: reverse, 0: coast. Nearest step of 80 mV; below kMinMv the chip has none (false),
  // above kMaxMv it is limited. The supply limits it too.
  bool drive_mv(int mv);
  bool coast() { return control(0); }     // outputs off; also ends a current limit fault
  bool brake() { return control(3); }     // motor shorted
  std::optional<Faults> faults();         // what happened since the last clear_faults(); nothing: no answer on the bus
  bool clear_faults();

 private:
  bool control(uint8_t v);
  vr::I2cDevice dev_;
};
