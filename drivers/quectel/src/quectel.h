// Quectel LTE modules over AT, with the module's own TCP/IP stack: EG91xN family (EG915N, EC200N/A) and
// EC200U family (EC200U, EG915U). No heap; every call has a timeout; URCs that arrive between commands are
// taken by poll() and by every command.
//
// Sources: EG91xN AT Commands Manual V1.5 (general commands, CME codes 12.5) and each family's TCP/IP Application
// Note (EG91xN V1.5, EC200U&EG915U V1.1): the socket commands and frames used here are the same in both. Sockets
// use buffer access mode: data waits in the module until read() asks for it (AT+QIRD), so a slow loop loses
// nothing. Timeouts follow the notes' flow chart: QIACT and QIOPEN 150 s, QIDEACT 40 s, QICLOSE 10 s.
#pragma once
#include <verino.h>

class Quectel {
 public:
  static constexpr const char* kName = "quectel";
  static constexpr uint8_t kSockets = 4;          // socket ids 0..3 (the module has 12; RAM is kept small)
  static constexpr uint16_t kMaxSend = 1460;      // TCP/IP note 2.4.10
  static constexpr uint16_t kMaxRead = 1500;      // TCP/IP note 2.4.11

  enum class Family : uint8_t { Eg91xn, Ec200u };
  enum class Status : uint8_t {
    Ok,
    Timeout,        // no final answer in time
    Error,          // ERROR or +CME ERROR: last_error() has the code when the module gave one
    NoSim,          // CME 10
    PinRequired,    // +CPIN: SIM PIN (unlock() first)
    Searching,      // not registered yet
    Denied,         // registration denied (stat 3): a subscription problem, retrying will not help
    Closed,         // the socket is not connected (closed by the peer or the network)
  };

  explicit Quectel(vr::Uart& uart, Family family = Family::Eg91xn) : uart_(uart), family_(family) {}

  // AT until the module answers (it may still be starting), then echo off and numeric CME errors.
  bool begin(uint32_t timeout_ms = 10000);
  Family family() const { return family_; }

  Status sim();                           // AT+CPIN?
  Status unlock(const char* pin);         // AT+CPIN=<pin>
  int csq();                              // AT+CSQ rssi 0..31, 99 unknown, -1 on error
  Status registration();                  // AT+CEREG? (LTE) then AT+CREG?: Ok when home or roaming
  Status wait_registered(uint32_t timeout_ms);

  Status set_apn(const char* apn, const char* user = "", const char* password = "");   // AT+QICSGP=1
  Status activate(uint32_t timeout_ms = 150000);   // AT+QIACT=1 (up to 150 s, TCP/IP note 2.4.3)
  bool active();                                   // AT+QIACT? lists context 1
  Status deactivate(uint32_t timeout_ms = 40000);  // AT+QIDEACT=1
  bool network_lost() const { return pdp_lost_; }  // +QIURC: "pdpdeact" seen since the last activate()

  // TCP client in buffer access mode. open() waits for +QIOPEN (up to 150 s, note 2.4.7).
  Status open(uint8_t id, const char* host, uint16_t port, uint32_t timeout_ms = 150000);
  int send(uint8_t id, const uint8_t* data, size_t n, uint32_t timeout_ms = 5000);   // bytes, -1 on error
  int send(uint8_t id, const char* text, uint32_t timeout_ms = 5000);
  // Bytes the module holds for the socket, read into buf (at most n, at most kMaxRead per call); 0 when none,
  // -1 on error. Waits up to timeout_ms for a "recv" URC when nothing is held.
  int read(uint8_t id, uint8_t* buf, size_t n, uint32_t timeout_ms = 0);
  bool connected(uint8_t id) const { return id < kSockets && sock_[id].open && !sock_[id].closed; }
  Status close(uint8_t id, uint32_t timeout_ms = 10000);

  void poll();                 // take pending URCs without sending a command
  int last_error() const { return last_error_; }   // CME code or TCP/IP <err> (e.g. 566 connect failed)

 private:
  struct Sock {
    bool open = false;
    bool closed = false;       // +QIURC: "closed" seen
    bool data = false;         // +QIURC: "recv" seen and not read empty since
  };
  void write_line(const char* cmd);
  bool next_line(uint32_t deadline);       // a line into line_ (without CR/LF); false on timeout
  bool urc(const char* l);                 // true when l was a URC (and was taken)
  Status command(const char* cmd, const char* prefix, char* out, size_t out_n, uint32_t timeout_ms);
  Status final_status(const char* l);
  bool wait_open_urc(uint8_t id, uint32_t deadline, int* err);
  static bool expired(uint32_t deadline);

  vr::Uart& uart_;
  Family family_;
  Sock sock_[kSockets];
  char line_[96];
  uint8_t len_ = 0;
  int last_error_ = 0;
  bool pdp_lost_ = false;
  int open_result_[kSockets] = {-1, -1, -1, -1};   // <err> of +QIOPEN, -1 until it comes
};
