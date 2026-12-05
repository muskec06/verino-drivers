"""Independent Quectel AT model for the native driver test: the module's side of a session.

Each step is (what the host must write, what the module answers). Answers are spelled from the manuals, not
from the driver: EG91xN AT Commands Manual V1.5 (factory default ATE1 so the first AT is echoed, table 12.2;
results framed <CR><LF>text<CR><LF>; +CPIN 5.3; +CEREG/+CREG <n>,<stat> 6.2/10.14; CME 10 = SIM not inserted,
12.5) and the EG91xN TCP/IP Application Note V1.5 (QICSGP 2.3.2, QIACT 2.3.3, QIOPEN with +QIOPEN after OK 2.3.5,
QISEND prompt 0D0A> by default 2.3.1 and SEND OK / SEND ERROR 2.3.8, QIRD framing 2.3.9, URCs 2.4, result 566 =
socket connect failed, chapter 4); the EC200U&EG915U note V1.1 frames these the same way.
MQTT frames from the EG91xN MQTT Application Note V1.4 (QMTOPEN 3.3.2 result codes, QMTCONN 3.3.4 with
<ret_code>, QMTSUB 3.3.6 with granted QoS, QMTPUBEX 3.3.8: > then data then OK then +QMTPUBEX, +QMTRECV in the
URC by default 4.2 and the example in 5.1, +QMTSTAT 4.1 err 1 = closed by the peer).
TLS frames from the EC200U&EG915U SSL Application Note V1.1 (QSSLCFG 2.2.1, QSSLOPEN with +QSSLOPEN after OK
2.2.2, QSSLSEND 2.2.3, QSSLRECV 2.2.4: +QSSLRECV: <n> then the bytes then OK, QSSLCLOSE 2.2.5, +QSSLURC 2.3,
579 = SSL handshake fail, chapter 5) and QMTCFG "ssl" (MQTT note 3.3.1).
What the host writes is recorded from the commands the driver is meant to use (that part is the driver's
contract, not derived from the manual): the module accepts any order of these.

Writes tests/native/test/test_quectel/expected.h. Run: python tests/models/quectel.py [--check]
"""
import sys
from pathlib import Path
from common import write_header

ROOT = Path(__file__).resolve().parents[2]


def res(*lines):
    return "".join(f"\r\n{l}\r\n" for l in lines)


OK = res("OK")
BEGIN = [("AT\r", "AT\r" + OK),            # ATE1 at power-up: the command comes back first
         ("ATE0\r", "ATE0\r" + OK),        # echo still on for this one
         ("AT+CMEE=1\r", OK),
         ("AT+QISDE=0\r", OK)]

ONLINE = BEGIN + [
    ("AT+CPIN?\r", res("+CPIN: READY", "OK")),
    ("AT+CEREG?\r", res("+CEREG: 0,2", "OK")),      # searching
    ("AT+CREG?\r", res("+CREG: 0,2", "OK")),
    ("AT+CEREG?\r", res("+CEREG: 0,1", "OK")),      # registered, home
    ('AT+QICSGP=1,1,"internet","","",0\r', OK),
    ("AT+QIACT=1\r", OK),
    ('AT+QIOPEN=1,0,"TCP","api.example.com",80,0,0\r', OK + res("+QIOPEN: 0,0")),
    ("AT+QISEND=0,5\r", "\r\n>"),
    ("hello", res("SEND OK") + res('+QIURC: "recv",0')),
    ("AT+QIRD=0,64\r", "\r\n+QIRD: 8\r\nre:hello\r\n" + OK),
    ("AT+QIRD=0,64\r", "\r\n+QIRD: 0\r\n" + OK + res('+QIURC: "closed",0')),
    ("AT+QICLOSE=0\r", OK),
]

OPEN_FAILS = BEGIN + [
    ('AT+QIOPEN=1,1,"TCP","10.0.0.9",8080,0,0\r', OK + res("+QIOPEN: 1,566")),
]

SEND_FULL = BEGIN + [
    ('AT+QIOPEN=1,3,"TCP","x",80,0,0\r', OK + res("+QIOPEN: 3,0")),
    ("AT+QISEND=3,2\r", "\r\n>"),
    ("ab", res("SEND ERROR")),                    # the module's send buffer is full (EG91xN note 2.3.8)
]

MQTT = BEGIN + [
    ('AT+QMTOPEN=0,"broker.example.com",1883\r', OK + res("+QMTOPEN: 0,0")),
    ('AT+QMTCONN=0,"dev1"\r', OK + res("+QMTCONN: 0,0,0")),
    ('AT+QMTSUB=0,1,"cmd/#",1\r', OK + res("+QMTSUB: 0,1,0,1")),
    ('AT+QMTPUBEX=0,0,0,0,"tele/t",4\r', "\r\n>"),
    ("21.5", OK + res("+QMTPUBEX: 0,0,0") + res('+QMTRECV: 0,0,"cmd/led","on, please"')),
    ('AT+QMTPUBEX=0,2,1,0,"tele/t",2\r', "\r\n>"),
    ("ok", OK + res("+QMTPUBEX: 0,2,0")),
    ("AT+CSQ\r", res("+QMTSTAT: 0,1") + res("+CSQ: 20,99", "OK")),
]

MQTT_DROPPED = BEGIN + [   # a connection the network dropped: QoS 1 gives up after the retries (note 3.3.8)
    ('AT+QMTCFG="keepalive",0,30\r', OK),
    ('AT+QMTCFG="timeout",0,5,3,0\r', OK),
    ('AT+QMTOPEN=0,"b",1883\r', OK + res("+QMTOPEN: 0,0")),
    ('AT+QMTCONN=0,"dev"\r', OK + res("+QMTCONN: 0,0,0")),
    ('AT+QMTPUBEX=0,1,1,0,"t",1\r', "\r\n>"),
    ("x", OK + res("+QMTPUBEX: 0,1,1,1") + res("+QMTPUBEX: 0,1,2")),   # a resend notice, then failed
    ("AT+QMTCLOSE=0\r", OK + res("+QMTCLOSE: 0,0")),
]

TLS = BEGIN + [
    ('AT+QSSLCFG="seclevel",1,1\r', OK),
    ('AT+QSSLCFG="cacert",1,"UFS:ca.pem"\r', OK),
    ('AT+QSSLOPEN=1,1,2,"api.example.com",443,0\r', OK + res("+QSSLOPEN: 2,0")),
    ("AT+QSSLSEND=2,4\r", "\r\n>"),
    ("ping", res("SEND OK") + res('+QSSLURC: "recv",2')),
    ("AT+QSSLRECV=2,64\r", "\r\n+QSSLRECV: 4\r\npong\r\n" + OK),
    ("AT+QSSLRECV=2,64\r", "\r\n+QSSLRECV: 0\r\n" + OK + res('+QSSLURC: "closed",2')),
    ("AT+QSSLCLOSE=2\r", OK),
    ('AT+QSSLOPEN=1,1,3,"api.example.com",80,0\r', OK + res("+QSSLOPEN: 3,579")),   # handshake failed
    ('AT+QMTCFG="ssl",1,1,1\r', OK),
]

MQTT_REFUSED = BEGIN + [
    ('AT+QMTOPEN=1,"b",1883\r', OK + res("+QMTOPEN: 1,0")),
    ('AT+QMTCONN=1,"dev2","user","bad"\r', OK + res("+QMTCONN: 1,0,4")),   # bad user name or password
]

NO_SIM = BEGIN + [("AT+CPIN?\r", res("+CME ERROR: 10"))]

NETWORK_LOST = BEGIN + [
    ('AT+QIOPEN=1,2,"TCP","x",80,0,0\r', OK + res("+QIOPEN: 2,0")),
    ("AT+CSQ\r", res('+QIURC: "pdpdeact",1') + res("+CSQ: 99,99", "OK")),
]


def c_bytes(s: str) -> str:
    return '"' + s.replace("\\", "\\\\").replace('"', '\\"').replace("\r", "\\r").replace("\n", "\\n") + '"'


def table(name, steps):
    rows = "\n".join(f"    {{{c_bytes(w)}, {c_bytes(a)}}}," for w, a in steps)
    return f"static const Step {name}[] = {{\n{rows}\n}};\n"


def main(check: bool) -> int:
    text = ("// Generated by tests/models/quectel.py: do not edit.\n#pragma once\n"
            "struct Step { const char* host; const char* module; };\n\n"
            + table("kOnline", ONLINE) + "\n" + table("kOpenFails", OPEN_FAILS) + "\n"
            + table("kSendFull", SEND_FULL) + "\n" + table("kNoSim", NO_SIM) + "\n" + table("kMqtt", MQTT) + "\n" + table("kMqttRefused", MQTT_REFUSED) + "\n" + table("kMqttDropped", MQTT_DROPPED) + "\n" + table("kTls", TLS) + "\n" + table("kNetworkLost", NETWORK_LOST))
    return write_header(ROOT / "tests/native/test/test_quectel/expected.h", text, check)


if __name__ == "__main__":
    sys.exit(main("--check" in sys.argv))
