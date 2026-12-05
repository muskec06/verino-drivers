#include "quectel.h"

#include <stdlib.h>
#include <string.h>

namespace {
bool starts(const char* s, const char* p) { return strncmp(s, p, strlen(p)) == 0; }
}  // namespace

bool Quectel::expired(uint32_t deadline) { return static_cast<int32_t>(vr::millis() - deadline) >= 0; }

void Quectel::write_line(const char* cmd) {
  uart_.write(cmd);
  uart_.write("\r");
}

// One line from the module. Empty lines are skipped; a line longer than line_ is cut (the rest is read and
// dropped with it). The "> " prompt has no line end: it is returned as the line ">".
bool Quectel::next_line(uint32_t deadline) {
  for (;;) {
    uint8_t c;
    uint32_t now = vr::millis();
    uint32_t wait = expired(deadline) ? 0 : deadline - now;
    if (uart_.read(&c, 1, wait > 50 ? 50 : wait) != 1) {
      if (expired(deadline)) return false;
      continue;
    }
    if (c == '\r') continue;
    if (c == '\n') {
      if (len_ == 0) continue;
      line_[len_] = 0;
      len_ = 0;
      return true;
    }
    if (c == '>' && len_ == 0) {   // AT+QISEND prompt
      line_[0] = '>';
      line_[1] = 0;
      return true;
    }
    if (len_ < sizeof line_ - 1) line_[len_++] = static_cast<char>(c);
  }
}

// URCs from the TCP/IP note 2.5 and the registration URCs; the rest of a line is not a URC.
bool Quectel::urc(const char* l) {
  // TCP (TCP/IP note 2.5) and TLS (SSL note 2.3) sockets share the ids; the URCs differ only in their prefix
  const char* rest = starts(l, "+QIURC: ") ? l + 8 : starts(l, "+QSSLURC: ") ? l + 10 : nullptr;
  if (rest && starts(rest, "\"recv\",")) {
    int id = atoi(rest + 7);
    if (id >= 0 && id < kSockets) sock_[id].data = true;
    return true;
  }
  if (rest && starts(rest, "\"closed\",")) {
    int id = atoi(rest + 9);
    if (id >= 0 && id < kSockets) sock_[id].closed = true;
    return true;
  }
  if (starts(l, "+QIURC: \"pdpdeact\"")) {
    pdp_lost_ = true;
    for (auto& s : sock_) if (s.open) s.closed = true;
    return true;
  }
  if (starts(l, "+QIOPEN: ") || starts(l, "+QSSLOPEN: ")) {
    int id = atoi(l + (l[2] == 'I' ? 9 : 11));
    const char* comma = strchr(l, ',');
    if (id >= 0 && id < kSockets && comma) open_result_[id] = atoi(comma + 1);
    return true;
  }
  if (mqtt_urc(l)) return true;
  return starts(l, "+QIURC:") || starts(l, "+QSSLURC:") || starts(l, "+CREG: ") || starts(l, "+CEREG: ") || starts(l, "+CGREG: ") ||
         starts(l, "+CPIN: ") || starts(l, "+QIND:") || starts(l, "+QUSIM:") || strcmp(l, "RDY") == 0;
}

Quectel::Status Quectel::final_status(const char* l) {
  if (strcmp(l, "OK") == 0) return Status::Ok;
  if (starts(l, "+CME ERROR: ")) {
    last_error_ = atoi(l + 12);
    return last_error_ == 10 ? Status::NoSim : Status::Error;
  }
  return Status::Error;   // "ERROR"
}

// Sends cmd and reads to OK / ERROR / +CME ERROR. The first line starting with prefix (if given) is copied to
// out. URCs on the way are taken; the module's echo of cmd (ATE1 before begin() turned it off) is skipped.
Quectel::Status Quectel::command(const char* cmd, const char* prefix, char* out, size_t out_n, uint32_t timeout_ms) {
  poll();
  write_line(cmd);
  uint32_t deadline = vr::millis() + timeout_ms;
  if (out && out_n) out[0] = 0;
  while (next_line(deadline)) {
    if (strcmp(line_, "OK") == 0 || strcmp(line_, "ERROR") == 0 || starts(line_, "+CME ERROR: "))
      return final_status(line_);
    if (prefix && starts(line_, prefix) && out && out_n && !out[0]) {
      strncpy(out, line_, out_n - 1);
      out[out_n - 1] = 0;
      continue;
    }
    if (strcmp(line_, cmd) == 0) continue;   // echo
    urc(line_);
  }
  return Status::Timeout;
}

void Quectel::poll() {
  while (uart_.available()) {
    if (!next_line(vr::millis() + 20)) return;
    urc(line_);
  }
}

bool Quectel::begin(uint32_t timeout_ms) {
  uint32_t deadline = vr::millis() + timeout_ms;
  while (command("AT", nullptr, nullptr, 0, 300) != Status::Ok) {
    if (expired(deadline)) return false;
  }
  return command("ATE0", nullptr, nullptr, 0, 300) == Status::Ok &&
         command("AT+CMEE=1", nullptr, nullptr, 0, 300) == Status::Ok &&
         command("AT+QISDE=0", nullptr, nullptr, 0, 300) == Status::Ok;   // no echo of sent data (note 2.4.18)
}

Quectel::Status Quectel::sim() {
  char r[32];
  Status s = command("AT+CPIN?", "+CPIN: ", r, sizeof r, 5000);   // manual 5.3: 5 s
  if (s != Status::Ok) return s;
  if (strcmp(r, "+CPIN: READY") == 0) return Status::Ok;
  return strstr(r, "PIN") ? Status::PinRequired : Status::Error;
}

Quectel::Status Quectel::unlock(const char* pin) {
  char cmd[32];
  vr::format(cmd, sizeof cmd, "AT+CPIN=\"%s\"", pin);
  return command(cmd, nullptr, nullptr, 0, 5000);
}

int Quectel::csq() {
  char r[24];
  if (command("AT+CSQ", "+CSQ: ", r, sizeof r, 300) != Status::Ok || !r[0]) return -1;
  return atoi(r + 6);
}

// +CEREG: <n>,<stat>[,...] / +CREG: same shape (manual 6.2, 10.14): stat 1 home, 5 roaming, 3 denied.
Quectel::Status Quectel::registration() {
  const char* cmds[2] = {"AT+CEREG?", "AT+CREG?"};
  const char* pre[2] = {"+CEREG: ", "+CREG: "};
  bool searching = false;
  for (int i = 0; i < 2; i++) {
    char r[40];
    Status s = command(cmds[i], pre[i], r, sizeof r, 300);
    if (s != Status::Ok) return s;
    const char* comma = strchr(r, ',');
    int stat = comma ? atoi(comma + 1) : 0;
    if (stat == 1 || stat == 5) return Status::Ok;
    if (stat == 3) return Status::Denied;
    searching = true;
  }
  return searching ? Status::Searching : Status::Error;
}

Quectel::Status Quectel::wait_registered(uint32_t timeout_ms) {
  uint32_t deadline = vr::millis() + timeout_ms;
  for (;;) {
    Status s = registration();
    if (s == Status::Ok || s == Status::Denied || s == Status::NoSim) return s;
    if (expired(deadline)) return s == Status::Searching ? Status::Timeout : s;
    vr::delay_ms(500);
  }
}

Quectel::Status Quectel::set_apn(const char* apn, const char* user, const char* password) {
  char cmd[160];
  vr::format(cmd, sizeof cmd, "AT+QICSGP=1,1,\"%s\",\"%s\",\"%s\",%d", apn, user, password, user[0] ? 1 : 0);
  return command(cmd, nullptr, nullptr, 0, 300);
}

Quectel::Status Quectel::activate(uint32_t timeout_ms) {
  Status s = command("AT+QIACT=1", nullptr, nullptr, 0, timeout_ms);
  if (s == Status::Ok) pdp_lost_ = false;
  else if (s == Status::Error) {
    char r[40];
    if (command("AT+QIGETERROR", "+QIGETERROR: ", r, sizeof r, 300) == Status::Ok && r[0]) last_error_ = atoi(r + 13);
  }
  return s;
}

bool Quectel::active() {
  char r[48];
  return command("AT+QIACT?", "+QIACT: 1,1", r, sizeof r, 300) == Status::Ok && r[0];
}

Quectel::Status Quectel::deactivate(uint32_t timeout_ms) {
  Status s = command("AT+QIDEACT=1", nullptr, nullptr, 0, timeout_ms);
  for (auto& k : sock_) k = Sock{};
  return s;
}

bool Quectel::wait_open_urc(uint8_t id, uint32_t deadline, int* err) {
  while (open_result_[id] < 0) {
    if (!next_line(deadline)) return false;
    urc(line_);
  }
  *err = open_result_[id];
  return true;
}

Quectel::Status Quectel::open(uint8_t id, const char* host, uint16_t port, uint32_t timeout_ms) {
  if (id >= kSockets) return Status::Error;
  char cmd[128];
  vr::format(cmd, sizeof cmd, "AT+QIOPEN=1,%u,\"TCP\",\"%s\",%u,0,0", id, host, port);
  return finish_open(id, cmd, timeout_ms, false);
}

Quectel::Status Quectel::ssl_config(uint8_t ctx, uint8_t seclevel, const char* cacert, const char* clientcert,
                                    const char* clientkey) {
  char cmd[120];
  vr::format(cmd, sizeof cmd, "AT+QSSLCFG=\"seclevel\",%u,%u", ctx, seclevel);
  Status s = command(cmd, nullptr, nullptr, 0, 300);
  const char* names[3] = {"cacert", "clientcert", "clientkey"};
  const char* paths[3] = {cacert, clientcert, clientkey};
  for (int i = 0; i < 3 && s == Status::Ok; i++) {
    if (!paths[i]) continue;
    vr::format(cmd, sizeof cmd, "AT+QSSLCFG=\"%s\",%u,\"%s\"", names[i], ctx, paths[i]);
    s = command(cmd, nullptr, nullptr, 0, 300);
  }
  return s;
}

Quectel::Status Quectel::open_tls(uint8_t id, uint8_t ctx, const char* host, uint16_t port, uint32_t timeout_ms) {
  if (id >= kSockets) return Status::Error;
  char cmd[128];
  vr::format(cmd, sizeof cmd, "AT+QSSLOPEN=1,%u,%u,\"%s\",%u,0", ctx, id, host, port);
  return finish_open(id, cmd, timeout_ms, true);
}

Quectel::Status Quectel::finish_open(uint8_t id, const char* cmd, uint32_t timeout_ms, bool tls) {
  open_result_[id] = -1;
  uint32_t deadline = vr::millis() + timeout_ms;
  Status s = command(cmd, nullptr, nullptr, 0, 5000);
  if (s != Status::Ok) {
    char r[40];
    if (s == Status::Error && command("AT+QIGETERROR", "+QIGETERROR: ", r, sizeof r, 300) == Status::Ok && r[0])
      last_error_ = atoi(r + 13);
    return s;
  }
  int err = -1;
  if (!wait_open_urc(id, deadline, &err)) {   // note 2.4.7: no URC in time -> close the socket
    char c[24];
    vr::format(c, sizeof c, tls ? "AT+QSSLCLOSE=%u" : "AT+QICLOSE=%u", id);
    command(c, nullptr, nullptr, 0, 10000);
    return Status::Timeout;
  }
  if (err != 0) {
    last_error_ = err;
    return Status::Error;
  }
  sock_[id] = Sock{};
  sock_[id].open = true;
  sock_[id].tls = tls;
  return Status::Ok;
}

int Quectel::send(uint8_t id, const uint8_t* data, size_t n, uint32_t timeout_ms) {
  if (!connected(id) || n == 0 || n > kMaxSend) return -1;
  char cmd[32];
  vr::format(cmd, sizeof cmd, sock_[id].tls ? "AT+QSSLSEND=%u,%u" : "AT+QISEND=%u,%u", id, static_cast<unsigned>(n));
  poll();
  write_line(cmd);
  uint32_t deadline = vr::millis() + timeout_ms;
  bool prompt = false;
  while (!prompt && next_line(deadline)) {
    if (strcmp(line_, ">") == 0) prompt = true;
    else if (strcmp(line_, "ERROR") == 0 || starts(line_, "+CME ERROR: ")) return -1;
    else urc(line_);
  }
  if (!prompt) return -1;
  uart_.write(data, n);
  while (next_line(deadline)) {
    if (strcmp(line_, "SEND OK") == 0) return static_cast<int>(n);
    // buffer full: SEND ERROR (EG91xN note 2.3.8) or SEND FAIL (EC200U note 2.4.10); ERROR otherwise
    if (strcmp(line_, "SEND ERROR") == 0 || strcmp(line_, "SEND FAIL") == 0 || strcmp(line_, "ERROR") == 0) return -1;
    urc(line_);
  }
  return -1;
}

int Quectel::send(uint8_t id, const char* text, uint32_t timeout_ms) {
  return send(id, reinterpret_cast<const uint8_t*>(text), strlen(text), timeout_ms);
}

// AT+QIRD=<id>,<n> answers +QIRD: <len>, then exactly <len> bytes, then OK (note 2.4.11).
int Quectel::read(uint8_t id, uint8_t* buf, size_t n, uint32_t timeout_ms) {
  if (id >= kSockets || !sock_[id].open) return -1;
  poll();
  if (!sock_[id].data && timeout_ms) {
    uint32_t deadline = vr::millis() + timeout_ms;
    while (!sock_[id].data && !sock_[id].closed && next_line(deadline)) urc(line_);
  }
  if (!sock_[id].data) return sock_[id].closed ? -1 : 0;
  if (n > kMaxRead) n = kMaxRead;
  char cmd[32];
  bool tls = sock_[id].tls;   // +QSSLRECV: <n> frames the bytes like +QIRD (SSL note 2.2.4)
  vr::format(cmd, sizeof cmd, tls ? "AT+QSSLRECV=%u,%u" : "AT+QIRD=%u,%u", id, static_cast<unsigned>(n));
  write_line(cmd);
  uint32_t deadline = vr::millis() + 5000;
  int len = -1;
  while (len < 0 && next_line(deadline)) {
    if (starts(line_, tls ? "+QSSLRECV: " : "+QIRD: ")) len = atoi(line_ + (tls ? 11 : 7));
    else if (strcmp(line_, "ERROR") == 0 || starts(line_, "+CME ERROR: ")) return -1;
    else urc(line_);
  }
  if (len < 0 || static_cast<size_t>(len) > n) return -1;
  if (len > 0 && uart_.read(buf, static_cast<size_t>(len), 5000) != static_cast<size_t>(len)) return -1;
  while (next_line(deadline)) {
    if (strcmp(line_, "OK") == 0) break;
    urc(line_);
  }
  if (len == 0) sock_[id].data = false;   // read empty: the module sends a new URC for the next data
  return len;
}

Quectel::Status Quectel::close(uint8_t id, uint32_t timeout_ms) {
  if (id >= kSockets) return Status::Error;
  char cmd[24];
  vr::format(cmd, sizeof cmd, sock_[id].tls ? "AT+QSSLCLOSE=%u" : "AT+QICLOSE=%u", id);
  Status s = command(cmd, nullptr, nullptr, 0, timeout_ms);
  sock_[id] = Sock{};
  return s;
}

// --- MQTT ---------------------------------------------------------------------------------------------------
// URCs: +QMTOPEN: <idx>,<result>  +QMTCONN: <idx>,<result>[,<ret_code>]  +QMTSUB: <idx>,<msgid>,<result>[,..]
// +QMTPUBEX: <idx>,<msgid>,<result>  +QMTDISC: <idx>,<result>  +QMTSTAT: <idx>,<err_code>
// +QMTRECV: <idx>,<msgid>,"<topic>","<payload>" (recv/mode 0, no length: the defaults of both notes).
namespace {
const char* field(const char* l, int n) {   // after the n-th comma
  for (; n > 0 && l; n--) {
    l = strchr(l, ',');
    if (l) l++;
  }
  return l;
}
}  // namespace

bool Quectel::mqtt_urc(const char* l) {
  struct { const char* p; int Mqtt::*f; int at; } simple[] = {
      {"+QMTOPEN: ", &Mqtt::open, 1}, {"+QMTDISC: ", &Mqtt::disc, 1}, {"+QMTCLOSE: ", &Mqtt::close, 1}};
  for (auto& s : simple) {
    if (!starts(l, s.p)) continue;
    int idx = atoi(l + strlen(s.p));
    const char* v = field(l, s.at);
    if (idx >= 0 && idx < kMqttClients && v) mqtt_[idx].*(s.f) = atoi(v);
    return true;
  }
  int idx = -1;
  if (starts(l, "+QMTCONN: ")) {
    idx = atoi(l + 10);
    if (idx < 0 || idx >= kMqttClients) return true;
    const char* r = field(l, 1);
    const char* c = field(l, 2);
    mqtt_[idx].ret = c ? atoi(c) : 0;
    mqtt_[idx].conn = r ? atoi(r) : 2;
    mqtt_[idx].connected = mqtt_[idx].conn == 0 && mqtt_[idx].ret == 0;
    return true;
  }
  if (starts(l, "+QMTSUB: ") || starts(l, "+QMTPUBEX: ")) {
    bool sub = l[4] == 'S';
    idx = atoi(l + (sub ? 9 : 11));
    const char* id = field(l, 1);
    const char* r = field(l, 2);
    if (idx < 0 || idx >= kMqttClients || !id || !r || atoi(r) == 1) return true;   // 1: a resend notice
    if (sub && static_cast<uint16_t>(atoi(id)) == mqtt_[idx].sub_id) mqtt_[idx].sub = atoi(r);
    if (!sub && static_cast<uint16_t>(atoi(id)) == mqtt_[idx].pub_id) mqtt_[idx].pub = atoi(r);
    return true;
  }
  if (starts(l, "+QMTSTAT: ")) {
    idx = atoi(l + 10);
    if (idx >= 0 && idx < kMqttClients) mqtt_[idx].connected = false;
    return true;
  }
  if (starts(l, "+QMTRECV: ")) {
    idx = atoi(l + 10);
    const char* q1 = strchr(l, '"');
    const char* q2 = q1 ? strchr(q1 + 1, '"') : nullptr;
    const char* p1 = q2 ? strchr(q2 + 1, '"') : nullptr;
    const char* p2 = strrchr(l, '"');
    if (idx < 0 || idx >= kMqttClients || !p1 || p2 <= p1) return true;
    Mqtt& m = mqtt_[idx];
    size_t tn = static_cast<size_t>(q2 - q1 - 1), pn = static_cast<size_t>(p2 - p1 - 1);
    if (tn > sizeof m.topic - 1) tn = sizeof m.topic - 1;
    if (pn > kMaxPayload) pn = kMaxPayload;
    memcpy(m.topic, q1 + 1, tn);
    m.topic[tn] = 0;
    memcpy(m.payload, p1 + 1, pn);
    m.payload[pn] = 0;
    m.message = true;
    return true;
  }
  return false;
}

bool Quectel::wait_mqtt(int Mqtt::*f, uint8_t idx, uint32_t deadline) {
  while (mqtt_[idx].*f == -2) {
    if (!next_line(deadline)) return false;
    urc(line_);
  }
  return true;
}

Quectel::Status Quectel::mqtt_config(uint8_t idx, uint16_t keepalive_s, uint8_t pkt_timeout_s, uint8_t retries) {
  if (idx >= kMqttClients) return Status::Error;
  char cmd[64];
  vr::format(cmd, sizeof cmd, "AT+QMTCFG=\"keepalive\",%u,%u", idx, keepalive_s);
  Status s = command(cmd, nullptr, nullptr, 0, 300);
  if (s != Status::Ok) return s;
  vr::format(cmd, sizeof cmd, "AT+QMTCFG=\"timeout\",%u,%u,%u,0", idx, pkt_timeout_s, retries);
  return command(cmd, nullptr, nullptr, 0, 300);
}

Quectel::Status Quectel::mqtt_tls(uint8_t idx, uint8_t ctx) {
  if (idx >= kMqttClients) return Status::Error;
  char cmd[40];
  vr::format(cmd, sizeof cmd, "AT+QMTCFG=\"ssl\",%u,1,%u", idx, ctx);
  return command(cmd, nullptr, nullptr, 0, 300);
}

Quectel::Status Quectel::mqtt_open(uint8_t idx, const char* host, uint16_t port, uint32_t timeout_ms) {
  if (idx >= kMqttClients) return Status::Error;
  char cmd[140];
  vr::format(cmd, sizeof cmd, "AT+QMTOPEN=%u,\"%s\",%u", idx, host, port);
  mqtt_[idx] = Mqtt{};
  uint32_t deadline = vr::millis() + timeout_ms;
  Status s = command(cmd, nullptr, nullptr, 0, 5000);
  if (s != Status::Ok) return s;
  if (!wait_mqtt(&Mqtt::open, idx, deadline)) return Status::Timeout;
  last_error_ = mqtt_[idx].open;
  return mqtt_[idx].open == 0 ? Status::Ok : Status::Error;
}

Quectel::Status Quectel::mqtt_connect(uint8_t idx, const char* client_id, const char* user, const char* password,
                                      uint32_t timeout_ms) {
  if (idx >= kMqttClients) return Status::Error;
  char cmd[200];
  if (user)
    vr::format(cmd, sizeof cmd, "AT+QMTCONN=%u,\"%s\",\"%s\",\"%s\"", idx, client_id, user, password ? password : "");
  else
    vr::format(cmd, sizeof cmd, "AT+QMTCONN=%u,\"%s\"", idx, client_id);
  mqtt_[idx].conn = -2;
  uint32_t deadline = vr::millis() + timeout_ms;
  Status s = command(cmd, nullptr, nullptr, 0, 5000);
  if (s != Status::Ok) return s;
  if (!wait_mqtt(&Mqtt::conn, idx, deadline)) return Status::Timeout;
  last_error_ = mqtt_[idx].conn != 0 ? mqtt_[idx].conn : mqtt_[idx].ret;
  return mqtt_[idx].connected ? Status::Ok : Status::Error;
}

Quectel::Status Quectel::mqtt_subscribe(uint8_t idx, const char* topic, uint8_t qos, uint32_t timeout_ms) {
  if (!mqtt_connected(idx)) return Status::Closed;
  uint16_t id = ++msgid_ ? msgid_ : ++msgid_;   // 1..65535 (note 3.3.6)
  char cmd[120];
  vr::format(cmd, sizeof cmd, "AT+QMTSUB=%u,%u,\"%s\",%u", idx, id, topic, qos);
  mqtt_[idx].sub = -2;
  mqtt_[idx].sub_id = id;
  uint32_t deadline = vr::millis() + timeout_ms;
  Status s = command(cmd, nullptr, nullptr, 0, 5000);
  if (s != Status::Ok) return s;
  if (!wait_mqtt(&Mqtt::sub, idx, deadline)) return Status::Timeout;
  last_error_ = mqtt_[idx].sub;
  return mqtt_[idx].sub == 0 ? Status::Ok : Status::Error;
}

Quectel::Status Quectel::mqtt_publish(uint8_t idx, const char* topic, const char* payload, uint8_t qos, bool retain,
                                      uint32_t timeout_ms) {
  if (!mqtt_connected(idx) || qos > 1) return qos > 1 ? Status::Error : Status::Closed;
  size_t n = strlen(payload);
  if (n == 0 || n > kMaxRead) return Status::Error;
  uint16_t id = 0;
  if (qos) id = ++msgid_ ? msgid_ : ++msgid_;   // 0 only with QoS 0 (note 3.3.8)
  char cmd[120];
  vr::format(cmd, sizeof cmd, "AT+QMTPUBEX=%u,%u,%u,%u,\"%s\",%u", idx, id, qos, retain ? 1 : 0, topic,
             static_cast<unsigned>(n));
  mqtt_[idx].pub = -2;
  mqtt_[idx].pub_id = id;
  poll();
  write_line(cmd);
  uint32_t deadline = vr::millis() + timeout_ms;
  bool prompt = false;
  while (!prompt && next_line(deadline)) {
    if (strcmp(line_, ">") == 0) prompt = true;
    else if (strcmp(line_, "ERROR") == 0 || starts(line_, "+CME ERROR: ")) return final_status(line_);
    else urc(line_);
  }
  if (!prompt) return Status::Timeout;
  uart_.write(reinterpret_cast<const uint8_t*>(payload), n);
  Status s = Status::Timeout;
  while (next_line(deadline)) {
    if (strcmp(line_, "OK") == 0 || strcmp(line_, "ERROR") == 0 || starts(line_, "+CME ERROR: ")) {
      s = final_status(line_);
      break;
    }
    urc(line_);
  }
  if (s != Status::Ok) return s;
  if (!wait_mqtt(&Mqtt::pub, idx, deadline)) return Status::Timeout;
  last_error_ = mqtt_[idx].pub;
  return mqtt_[idx].pub == 0 ? Status::Ok : Status::Error;
}

Quectel::Status Quectel::mqtt_disconnect(uint8_t idx, uint32_t timeout_ms) {
  if (idx >= kMqttClients) return Status::Error;
  char cmd[24];
  vr::format(cmd, sizeof cmd, "AT+QMTDISC=%u", idx);
  mqtt_[idx].disc = -2;
  uint32_t deadline = vr::millis() + timeout_ms;
  Status s = command(cmd, nullptr, nullptr, 0, 5000);
  mqtt_[idx].connected = false;
  if (s != Status::Ok) return s;
  return wait_mqtt(&Mqtt::disc, idx, deadline) && mqtt_[idx].disc == 0 ? Status::Ok : Status::Timeout;
}

Quectel::Status Quectel::mqtt_close(uint8_t idx, uint32_t timeout_ms) {
  if (idx >= kMqttClients) return Status::Error;
  char cmd[24];
  vr::format(cmd, sizeof cmd, "AT+QMTCLOSE=%u", idx);
  mqtt_[idx].close = -2;
  uint32_t deadline = vr::millis() + timeout_ms;
  Status s = command(cmd, nullptr, nullptr, 0, 5000);
  mqtt_[idx].connected = false;
  if (s != Status::Ok) return s;
  return wait_mqtt(&Mqtt::close, idx, deadline) && mqtt_[idx].close == 0 ? Status::Ok : Status::Timeout;
}

bool Quectel::mqtt_message(uint8_t idx, const char** topic, const char** payload) {
  if (idx >= kMqttClients) return false;
  poll();
  if (!mqtt_[idx].message) return false;
  mqtt_[idx].message = false;
  *topic = mqtt_[idx].topic;
  *payload = mqtt_[idx].payload;
  return true;
}
