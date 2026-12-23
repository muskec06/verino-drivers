// Serial I2C memories with two address bytes for Verino: 24LC256-style EEPROMs and I2C FRAMs. Written from the
// Microchip 24LC256 (DS20001203Y) and Fujitsu MB85RC256V (DS501-00017) datasheets.
// An EEPROM writes page by page and answers nothing during its write cycle; write() splits the data at the page
// boundaries and waits for each cycle by acknowledge polling, so it returns when the data is stored.
#pragma once
#include <type_traits>
#include <verino.h>

class Eeprom24 {
 public:
  static constexpr const char* kName = "EEPROM24";
  struct Chip {
    uint32_t size;        // bytes, at most 65536
    uint16_t page;        // bytes a single write may fill; 0: no pages (FRAM)
    uint8_t write_ms;     // longest write cycle; 0: none (FRAM)
  };
  static constexpr Chip k24lc256{32768, 64, 5};
  static constexpr Chip kMb85rc256v{32768, 0, 0};

  // addr: 0x50..0x57 (pins A2..A0). Other chips of the family: give their size, page and write time.
  explicit Eeprom24(vr::I2c& bus, uint8_t addr = 0x50, const Chip& chip = k24lc256) : dev_(bus, addr), chip_(chip) {}
  bool begin() { return ready(); }                              // presence
  bool ready();                                                 // false while a write cycle runs (or nothing there)
  bool read(uint32_t at, uint8_t* data, size_t n);              // false: outside the memory, or a bus error
  bool write(uint32_t at, const uint8_t* data, size_t n);       // blocks: 5 ms at most for each 24LC256 page
  // A write-protected part (WP high) acknowledges a write and drops it: verify() tells.
  bool verify(uint32_t at, const uint8_t* data, size_t n);
  uint32_t size() const { return chip_.size; }

  // Plain structs and numbers, stored as they lie in memory.
  template <class T> bool read(uint32_t at, T& value) {
    static_assert(std::is_trivially_copyable_v<T> && !std::is_pointer_v<T>, "a plain struct or number");
    return read(at, reinterpret_cast<uint8_t*>(&value), sizeof(T));
  }
  template <class T> bool write(uint32_t at, const T& value) {
    static_assert(std::is_trivially_copyable_v<T> && !std::is_pointer_v<T>, "a plain struct or number");
    return write(at, reinterpret_cast<const uint8_t*>(&value), sizeof(T));
  }

 private:
  bool inside(uint32_t at, size_t n) const { return at <= chip_.size && n <= chip_.size - at; }
  bool wait_ready();
  vr::I2cDevice dev_;
  Chip chip_;
};
