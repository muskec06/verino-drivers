// W25Q serial NOR flash (W25Q16 to W25Q128) on SPI for Verino, written from the Winbond W25Q32JV data sheet (rev. G).
// Flash can only be written where it was erased (all FFh): erase() whole 4 KiB sectors, then write().
#pragma once
#include <type_traits>
#include <verino.h>

class W25q {
 public:
  static constexpr const char* kName = "W25Q";
  static constexpr uint32_t kSector = 4096, kBlock = 65536;

  W25q(vr::Spi& bus, vr::PinId cs, uint32_t hz = vr::mhz(8)) : dev_(bus, cs, hz) {}
  bool begin();                                                 // wakes it and reads its identity: the size follows from it. The calls
                                                                // below try it again while it has not answered
  bool ready();                                                 // it answers and no erase or write runs
  bool read(uint32_t at, uint8_t* data, size_t n);              // false: outside the memory, or no answer
  bool write(uint32_t at, const uint8_t* data, size_t n);       // blocks: 3 ms at most for each 128 bytes
  bool erase(uint32_t at, size_t n);                            // at and n in whole sectors; blocks: 0.4 s at most for each, 2 s for 64 KiB
  bool erase_all();                                             // blocks: 50 s at most for each 4 MiB
  bool verify(uint32_t at, const uint8_t* data, size_t n);
  uint32_t size() const { return size_; }                       // bytes; 0 before begin() found it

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
  bool inside(uint32_t at, size_t n) { return (size_ || begin()) && at <= size_ && n <= size_ - at; }
  bool status(uint8_t& s);
  bool wait_ready(uint32_t ms);
  bool write_enable();
  vr::SpiDevice dev_;
  uint32_t size_ = 0;
};
