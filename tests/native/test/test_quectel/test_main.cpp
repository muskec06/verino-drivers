// Quectel AT driver against an independent session model (tests/models/quectel.py): the hook plays the
// module, answering each complete host write with the model's bytes, and fails on anything unexpected.
#include <unity.h>
#include <verino.h>
#include <verino_native.h>
#include <quectel.h>
#include <string>
#include "expected.h"

namespace native = vr::native;

struct Session {
  const Step* steps = nullptr;
  size_t n = 0, at = 0;
  std::string got, error;
};

static void on_write(void* ctx, const uint8_t* data, size_t len) {
  auto* s = static_cast<Session*>(ctx);
  s->got.append(reinterpret_cast<const char*>(data), len);
  while (s->at < s->n) {
    std::string want = s->steps[s->at].host;
    if (s->got.size() < want.size()) {
      if (want.compare(0, s->got.size(), s->got) != 0 && s->error.empty()) s->error = "unexpected: " + s->got;
      return;
    }
    if (s->got.compare(0, want.size(), want) != 0) {
      if (s->error.empty()) s->error = "step " + std::to_string(s->at) + " wanted " + want + " got " + s->got;
      return;
    }
    s->got.erase(0, want.size());
    native::uart_feed(2, s->steps[s->at].module);
    s->at++;
  }
  if (!s->got.empty() && s->error.empty()) s->error = "after the session: " + s->got;
}

vr::Uart uart{{2, 17, 16}};

template <size_t N>
static Session start(const Step (&steps)[N]) {
  Session s;
  s.steps = steps;
  s.n = N;
  return s;
}

void setUp() { native::reset(); native::log_quiet(true); }
void tearDown() {}

static void done(Session& s) {
  TEST_ASSERT_TRUE_MESSAGE(s.error.empty(), s.error.c_str());
  TEST_ASSERT_EQUAL_UINT32_MESSAGE(s.n, s.at, "not every step of the session happened");
}

static void test_online_send_read_and_peer_close() {
  Session s = start(kOnline);
  native::uart_on_write(2, on_write, &s);
  Quectel m{uart};
  TEST_ASSERT_TRUE(m.begin(2000));
  TEST_ASSERT_EQUAL(Quectel::Status::Ok, m.sim());
  uint32_t t0 = vr::millis();
  TEST_ASSERT_EQUAL(Quectel::Status::Ok, m.wait_registered(10000));
  TEST_ASSERT_GREATER_OR_EQUAL_UINT32(500, vr::millis() - t0);   // waited between the two queries
  TEST_ASSERT_EQUAL(Quectel::Status::Ok, m.set_apn("internet"));
  TEST_ASSERT_EQUAL(Quectel::Status::Ok, m.activate());
  TEST_ASSERT_EQUAL(Quectel::Status::Ok, m.open(0, "api.example.com", 80, 5000));
  TEST_ASSERT_TRUE(m.connected(0));
  TEST_ASSERT_EQUAL(5, m.send(0, "hello"));
  uint8_t buf[64];
  int n = m.read(0, buf, sizeof buf);
  TEST_ASSERT_EQUAL(8, n);
  TEST_ASSERT_EQUAL_MEMORY("re:hello", buf, 8);
  TEST_ASSERT_EQUAL(0, m.read(0, buf, sizeof buf));    // read empty; the closed URC follows
  m.poll();
  TEST_ASSERT_FALSE(m.connected(0));
  TEST_ASSERT_EQUAL(Quectel::Status::Ok, m.close(0));
  done(s);
}

static void test_open_failure_reports_the_module_error() {
  Session s = start(kOpenFails);
  native::uart_on_write(2, on_write, &s);
  Quectel m{uart};
  TEST_ASSERT_TRUE(m.begin(2000));
  TEST_ASSERT_EQUAL(Quectel::Status::Error, m.open(1, "10.0.0.9", 8080, 5000));
  TEST_ASSERT_EQUAL(566, m.last_error());
  TEST_ASSERT_FALSE(m.connected(1));
  TEST_ASSERT_EQUAL(-1, m.send(1, "x"));    // nothing is written for a socket that is not open
  done(s);
}

static void test_full_send_buffer_fails_at_once() {
  Session s = start(kSendFull);
  native::uart_on_write(2, on_write, &s);
  Quectel m{uart};
  TEST_ASSERT_TRUE(m.begin(2000));
  TEST_ASSERT_EQUAL(Quectel::Status::Ok, m.open(3, "x", 80, 5000));
  uint32_t t0 = vr::millis();
  TEST_ASSERT_EQUAL(-1, m.send(3, "ab"));
  TEST_ASSERT_LESS_THAN_UINT32(100, vr::millis() - t0);   // SEND ERROR is an answer, not a timeout
  done(s);
}

static void test_no_sim_is_its_own_status() {
  Session s = start(kNoSim);
  native::uart_on_write(2, on_write, &s);
  Quectel m{uart};
  TEST_ASSERT_TRUE(m.begin(2000));
  TEST_ASSERT_EQUAL(Quectel::Status::NoSim, m.sim());
  TEST_ASSERT_EQUAL(10, m.last_error());
  done(s);
}

static void test_pdp_loss_closes_sockets() {
  Session s = start(kNetworkLost);
  native::uart_on_write(2, on_write, &s);
  Quectel m{uart};
  TEST_ASSERT_TRUE(m.begin(2000));
  TEST_ASSERT_EQUAL(Quectel::Status::Ok, m.open(2, "x", 80, 5000));
  TEST_ASSERT_TRUE(m.connected(2));
  TEST_ASSERT_EQUAL(99, m.csq());           // the URC arrives inside this command's answer
  TEST_ASSERT_TRUE(m.network_lost());
  TEST_ASSERT_FALSE(m.connected(2));
  done(s);
}

static void test_mqtt_connect_publish_receive_and_loss() {
  Session s = start(kMqtt);
  native::uart_on_write(2, on_write, &s);
  Quectel m{uart};
  TEST_ASSERT_TRUE(m.begin(2000));
  TEST_ASSERT_EQUAL(Quectel::Status::Ok, m.mqtt_open(0, "broker.example.com", 1883, 5000));
  TEST_ASSERT_EQUAL(Quectel::Status::Ok, m.mqtt_connect(0, "dev1"));
  TEST_ASSERT_TRUE(m.mqtt_connected(0));
  TEST_ASSERT_EQUAL(Quectel::Status::Ok, m.mqtt_subscribe(0, "cmd/#", 1));
  TEST_ASSERT_EQUAL(Quectel::Status::Ok, m.mqtt_publish(0, "tele/t", "21.5"));
  const char* topic = nullptr;
  const char* payload = nullptr;
  TEST_ASSERT_TRUE(m.mqtt_message(0, &topic, &payload));   // the URC came with the publish answer
  TEST_ASSERT_EQUAL_STRING("cmd/led", topic);
  TEST_ASSERT_EQUAL_STRING("on, please", payload);         // a comma inside the payload stays
  TEST_ASSERT_FALSE(m.mqtt_message(0, &topic, &payload));
  TEST_ASSERT_EQUAL(Quectel::Status::Ok, m.mqtt_publish(0, "tele/t", "ok", 1));   // QoS 1: msgid 2
  TEST_ASSERT_EQUAL(20, m.csq());
  TEST_ASSERT_FALSE(m.mqtt_connected(0));                  // +QMTSTAT arrived inside the CSQ answer
  TEST_ASSERT_EQUAL(Quectel::Status::Closed, m.mqtt_publish(0, "tele/t", "x"));
  done(s);
}

static void test_mqtt_refused_connection_reports_the_return_code() {
  Session s = start(kMqttRefused);
  native::uart_on_write(2, on_write, &s);
  Quectel m{uart};
  TEST_ASSERT_TRUE(m.begin(2000));
  TEST_ASSERT_EQUAL(Quectel::Status::Ok, m.mqtt_open(1, "b", 1883, 5000));
  TEST_ASSERT_EQUAL(Quectel::Status::Error, m.mqtt_connect(1, "dev2", "user", "bad"));
  TEST_ASSERT_EQUAL(4, m.last_error());
  TEST_ASSERT_FALSE(m.mqtt_connected(1));
  done(s);
}

static void test_mqtt_qos1_failure_after_the_resend_notice() {
  Session s = start(kMqttDropped);
  native::uart_on_write(2, on_write, &s);
  Quectel m{uart};
  TEST_ASSERT_TRUE(m.begin(2000));
  TEST_ASSERT_EQUAL(Quectel::Status::Ok, m.mqtt_config(0, 30));
  TEST_ASSERT_EQUAL(Quectel::Status::Ok, m.mqtt_open(0, "b", 1883, 5000));
  TEST_ASSERT_EQUAL(Quectel::Status::Ok, m.mqtt_connect(0, "dev"));
  TEST_ASSERT_EQUAL(Quectel::Status::Error, m.mqtt_publish(0, "t", "x", 1));
  TEST_ASSERT_EQUAL(2, m.last_error());                   // failed to send, not the resend notice (1)
  TEST_ASSERT_EQUAL(Quectel::Status::Ok, m.mqtt_close(0));
  TEST_ASSERT_FALSE(m.mqtt_connected(0));
  done(s);
}

static void test_tls_socket_and_handshake_failure() {
  Session s = start(kTls);
  native::uart_on_write(2, on_write, &s);
  Quectel m{uart};
  TEST_ASSERT_TRUE(m.begin(2000));
  TEST_ASSERT_EQUAL(Quectel::Status::Ok, m.ssl_config(1, 1, "UFS:ca.pem"));
  TEST_ASSERT_EQUAL(Quectel::Status::Ok, m.open_tls(2, 1, "api.example.com", 443, 5000));
  TEST_ASSERT_EQUAL(4, m.send(2, "ping"));                 // QSSLSEND, not QISEND
  uint8_t buf[64];
  TEST_ASSERT_EQUAL(4, m.read(2, buf, sizeof buf));        // QSSLRECV framing
  TEST_ASSERT_EQUAL_MEMORY("pong", buf, 4);
  TEST_ASSERT_EQUAL(0, m.read(2, buf, sizeof buf));
  m.poll();
  TEST_ASSERT_FALSE(m.connected(2));                       // +QSSLURC: "closed"
  TEST_ASSERT_EQUAL(Quectel::Status::Ok, m.close(2));      // QSSLCLOSE
  TEST_ASSERT_EQUAL(Quectel::Status::Error, m.open_tls(3, 1, "api.example.com", 80, 5000));
  TEST_ASSERT_EQUAL(579, m.last_error());
  TEST_ASSERT_EQUAL(Quectel::Status::Ok, m.mqtt_tls(1, 1));
  done(s);
}

static void test_silent_module_times_out() {
  Quectel m{uart};
  uint32_t t0 = vr::millis();
  TEST_ASSERT_FALSE(m.begin(1000));
  TEST_ASSERT_GREATER_OR_EQUAL_UINT32(1000, vr::millis() - t0);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_online_send_read_and_peer_close);
  RUN_TEST(test_open_failure_reports_the_module_error);
  RUN_TEST(test_full_send_buffer_fails_at_once);
  RUN_TEST(test_no_sim_is_its_own_status);
  RUN_TEST(test_pdp_loss_closes_sockets);
  RUN_TEST(test_mqtt_connect_publish_receive_and_loss);
  RUN_TEST(test_mqtt_refused_connection_reports_the_return_code);
  RUN_TEST(test_mqtt_qos1_failure_after_the_resend_notice);
  RUN_TEST(test_tls_socket_and_handshake_failure);
  RUN_TEST(test_silent_module_times_out);
  return UNITY_END();
}
