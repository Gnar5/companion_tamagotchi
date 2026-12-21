#!/usr/bin/env python3
"""Builds integration/fixtures/ble_m2.json: the M2 ("first contact") profile of the PROPOSED Companion Link
protocol, as byte-exact examples. See ../M2_PROFILE.md.

What is in the file:
  info, gate      example values of the two readable characteristics
  messages        every M2 message, as JSON and as the UTF-8 bytes the examples use
  transcripts     ordered sessions: what is read, written and notified, frame by frame
  framing_vectors frames a receiver must accept or throw away, with what it must do
  message_vectors whole messages (already put back together) a receiver must accept or refuse

Framing is tested against the fixed bytes here. Messages are compared BY VALUE: key order, spacing and how a
number is spelled are not part of the contract (section 8 of the profile).

Nothing here runs on a Companion. The file also holds a small reference receiver (class Receiver) which every
vector is run through before the file is written, so the vectors and the rules cannot drift apart.

Usage:  python3 integration/tools/make_m2_fixtures.py        (rewrites the JSON and checks itself)
"""
import json, os, struct

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "..", "fixtures", "ble_m2.json")

UUID_BASE = "876B{:04X}-2353-428A-87E6-5A76983E7BBB"
UUIDS = {"service": UUID_BASE.format(1), "info": UUID_BASE.format(2), "rx": UUID_BASE.format(3), "tx": UUID_BASE.format(4), "gate": UUID_BASE.format(5)}

HEADER = 3                 # msg_id, index, count
TOY_ACCEPTS = 256          # largest message the toy accepts in M2 (Info bytes 12..13, hello's max_msg)
TOY_SENDS = 1024           # largest message the toy sends in M2; an app must accept at least this
FRAME_CAP = 253            # largest frame either side sends
GAP_MS = 5000              # a message whose next frame is this late is thrown away
ID_MAX = 2147483647
INT_MIN, INT_MAX = -2147483648, 2147483647   # every number in a message, at any depth
OP_MAX = 24                # an op is 1 to 24 characters


def compact(obj):
    return json.dumps(obj, separators=(",", ":"), ensure_ascii=False).encode("utf-8")


def frames(msg_id, payload, att_payload):
    room = att_payload - HEADER
    parts = [payload[i:i + room] for i in range(0, len(payload), room)]
    assert parts and len(parts) <= 255
    return [bytes([msg_id & 255, i, len(parts)]) + p for i, p in enumerate(parts)]


def info_value(unit, fw, flags, major_max=1, major_min=1, minor=0, enc=1, max_msg=TOY_ACCEPTS):
    return struct.pack("<BBBB3s3sBBHH", 1, major_max, major_min, minor, bytes.fromhex(unit), bytes(fw), flags, enc, max_msg, 0)


# ---------- the reference receiver: sections 7 and 8 of the profile, in code ----------
class Receiver:
    """Puts frames back together and checks the message. One per direction, per connection.

    feed(frame, at_ms) returns None while a message is incomplete, or a dict:
      {"message": obj}                       a whole, valid message
      {"discard": why}                       thrown away; `why` is one of the names in WHY
    """
    WHY = ("header", "count_zero", "index", "not_first", "order", "count_changed", "msg_id_changed", "empty_piece",
           "frame_too_long", "too_large", "late", "utf8", "json", "not_object", "duplicate_key", "number", "null", "envelope")

    def __init__(self, max_message, frame_cap=FRAME_CAP):
        self.max_message, self.frame_cap = max_message, frame_cap
        self.reset()

    def reset(self):                       # also what a disconnect does
        self.mid = self.count = None
        self.next = 0
        self.buf = b""
        self.last_ms = None

    def feed(self, frame, at_ms=0):
        if self.mid is not None and self.last_ms is not None and at_ms - self.last_ms >= GAP_MS:
            self.reset()                   # the partial message died of old age; this frame is looked at afresh
            late = True
        else:
            late = False
        if len(frame) > self.frame_cap:
            self.reset(); return {"discard": "frame_too_long"}
        if len(frame) < HEADER:
            self.reset(); return {"discard": "header"}
        mid, index, count = frame[0], frame[1], frame[2]
        piece = frame[HEADER:]
        if count == 0:
            self.reset(); return {"discard": "count_zero"}
        if index >= count:
            self.reset(); return {"discard": "index"}
        if not piece:
            self.reset(); return {"discard": "empty_piece"}
        if self.mid is None:
            if index != 0:                 # a message can only begin at its first frame
                return {"discard": "late" if late else "not_first"}
            self.mid, self.count, self.next, self.buf = mid, count, 0, b""
        elif index == 0 and mid != self.mid:
            # a new message begins: whatever was half-received is dropped and this one is taken up
            self.mid, self.count, self.next, self.buf = mid, count, 0, b""
        elif mid != self.mid:
            self.reset(); return {"discard": "msg_id_changed"}
        elif count != self.count:
            self.reset(); return {"discard": "count_changed"}
        elif index != self.next:
            self.reset(); return {"discard": "order"}
        self.buf += piece
        self.next += 1
        self.last_ms = at_ms
        if len(self.buf) > self.max_message:
            self.reset(); return {"discard": "too_large"}
        if self.next < self.count:
            return None
        raw = self.buf
        self.reset()
        return check_message(raw)


def check_message(raw):
    """A whole message: UTF-8, one JSON object, a valid envelope, and at EVERY depth (inside keys the receiver does
    not know, too): no key twice, no null, and every number a whole number written as an integer token (no
    fraction, no exponent, so 2.0 and 2e0 are refused) from -2147483648 to 2147483647."""
    try:
        text = raw.decode("utf-8")
    except UnicodeDecodeError:
        return {"discard": "utf8"}

    class Dup(Exception):
        pass

    class Num(Exception):
        pass

    def no_float(token):                   # any number written with a fraction or an exponent
        raise Num()

    def whole(token):
        v = int(token)
        if not INT_MIN <= v <= INT_MAX:
            raise Num()
        return v

    def has_null(v):
        if v is None:
            return True
        if isinstance(v, dict):
            return any(has_null(x) for x in v.values())
        if isinstance(v, list):
            return any(has_null(x) for x in v)
        return False

    def pairs(items):
        keys = [k for k, _ in items]
        if len(keys) != len(set(keys)):
            raise Dup()
        return dict(items)
    try:
        obj = json.loads(text, object_pairs_hook=pairs, parse_float=no_float, parse_int=whole, parse_constant=no_float)
    except Dup:
        return {"discard": "duplicate_key"}
    except Num:
        return {"discard": "number"}
    except ValueError:
        return {"discard": "json"}
    if not isinstance(obj, dict):
        return {"discard": "not_object"}
    if has_null(obj):
        return {"discard": "null"}
    if not envelope_ok(obj):
        return {"discard": "envelope"}
    return {"message": obj}


def is_int(v, lo, hi):
    return isinstance(v, int) and not isinstance(v, bool) and lo <= v <= hi


def envelope_ok(o):
    t = o.get("t")
    if t == "req":
        return is_int(o.get("id"), 1, ID_MAX) and isinstance(o.get("op"), str) and 1 <= len(o["op"]) <= OP_MAX and isinstance(o.get("a", {}), dict)
    if t == "res":
        if not is_int(o.get("id"), 0, ID_MAX) or not isinstance(o.get("ok"), bool):
            return False
        if o["ok"]:
            return o["id"] >= 1 and isinstance(o.get("r"), dict)
        e = o.get("err")
        return isinstance(e, dict) and isinstance(e.get("code"), str)
    if t == "evt":
        return is_int(o.get("seq"), 1, ID_MAX) and isinstance(o.get("ev"), str) and isinstance(o.get("d", {}), dict)
    return False


# ---------- one made-up toy, the same in every example ----------
UNIT = "0A1B2C"
FW = (0, 13, 0)
APP_ID = "EBESExQVFhcYGRobHB0eHw"
F_SETUP, F_PAIRING, F_BONDED, F_WIFI, F_BUSY = 1, 2, 4, 8, 16

info = {
    "layout": "u8 format=1, u8 proto_major_max, u8 proto_major_min, u8 proto_minor, u8[3] unit, u8[3] fw, u8 flags, u8 encodings, u16le max_message, u16le reserved",
    "flags": {"1": "set up", "2": "pairing mode open", "4": "has a bonded phone", "8": "a WiFi network is saved", "16": "busy (installing an update)"},
    "note": "The unit is zeros whenever pairing mode is closed, on every link, encrypted or not. After pairing, hello gives it.",
    "examples": [
        {"name": "pairing_open", "note": "Set up, WiFi saved, no phone bonded, pairing mode just opened on the toy. The only state in which the unit shows", "hex": info_value(UNIT, FW, F_SETUP | F_PAIRING | F_WIFI).hex()},
        {"name": "bonded_awake", "note": "Every day after pairing: awake, bonded, pairing closed. Unit zeros", "hex": info_value("000000", FW, F_SETUP | F_BONDED | F_WIFI).hex()},
        {"name": "incompatible_pairing_open", "note": "A later firmware that speaks only major 2, with pairing open: the app stops here, before any code is asked for", "hex": info_value(UNIT, (1, 2, 0), F_SETUP | F_PAIRING | F_WIFI, major_max=2, major_min=2).hex()},
        {"name": "incompatible_bonded", "note": "The same firmware on a toy this phone paired with long ago", "hex": info_value("000000", (1, 2, 0), F_SETUP | F_BONDED | F_WIFI, major_max=2, major_min=2).hex()},
        {"name": "future_major_2_and_1", "note": "Speaks 2 and 1: an M2 app carries on with 1", "hex": info_value("000000", (0, 20, 3), F_SETUP | F_BONDED | F_WIFI, major_max=2, major_min=1).hex()},
        {"name": "installing_update", "note": "Busy: the link is about to drop and the toy to restart", "hex": info_value("000000", FW, F_SETUP | F_BONDED | F_WIFI | F_BUSY).hex()},
    ],
    "never_seen": "A toy that is not set up (flag 1 clear), or that has no bonded phone and has pairing closed, does not advertise in M2, so its Info cannot be read.",
}
gate = {"layout": "u8 format=1, u8 reserved=0", "hex": "0100",
        "note": "Readable only over a link encrypted by a passkey bond. Anything else gets ATT error 0x05 (insufficient authentication), which is what makes iOS show its passkey sheet."}

HELLO_A = {"proto": [1, 1], "app": "0.1.0", "app_id": APP_ID, "max_msg": 1024}          # as an app sends it: no "os"
HELLO_A_OS = {"proto": [1, 1], "app": "0.1.0", "os": "iOS 18.2", "app_id": APP_ID, "max_msg": 4096}
HELLO_R = {"proto": 1, "minor": 0, "fw": "0.13.0", "unit": UNIT, "caps": ["status", "identify"], "max_msg": TOY_ACCEPTS,
           "role": "owner", "boot": 71, "now": 1798000000, "time_ok": True}
STATUS_R = {"unit": UNIT, "fw": "0.13.0", "pet": {"kind": "kitten", "pal": 0, "name": "Biscuit", "level": 5, "asleep": False}, "bat": {"pct": 80, "chg": False}}

M = []
def msg(name, who, note, obj):
    M.append({"name": name, "from": who, "note": note, "json": obj})
    return obj

msg("hello_req", "app", "The first request on every connection, always id 1. No phone or OS version: the toy needs none", {"t": "req", "id": 1, "op": "hello", "a": HELLO_A})
msg("hello_req_with_os", "app", "The optional 'os' field, OFF unless a developer switches it on for a bench session. The toy accepts it (at most 24 characters) and it changes nothing. Here the app also says it can take 4,096 bytes: that is the app's capacity only; the toy still sends at most 1,024", {"t": "req", "id": 1, "op": "hello", "a": HELLO_A_OS})
msg("hello_res", "toy", "M2 capabilities only. max_msg is the largest message the toy accepts; the toy itself sends up to 1,024 bytes", {"t": "res", "id": 1, "ok": True, "r": HELLO_R})
msg("hello_res_after_nap", "toy", "The same toy 40 minutes later: boot unchanged, now later", {"t": "res", "id": 1, "ok": True, "r": dict(HELLO_R, now=1798002400)})
msg("hello_res_after_restart", "toy", "The toy restarted in between: boot is one higher. The app throws away anything it remembered from the session before", {"t": "res", "id": 1, "ok": True, "r": dict(HELLO_R, boot=72, now=1798002400)})
msg("hello_res_clock_unknown", "toy", "A toy that has not learned the time since it started: now is 0 and time_ok false", {"t": "res", "id": 1, "ok": True, "r": dict(HELLO_R, now=0, time_ok=False)})
msg("hello_res_unsupported", "toy", "Info looked fine but the versions do not meet after all. The one thing the toy may send before a session: a direct answer to a well-formed first hello. Then the toy drops the link; no session was opened", {"t": "res", "id": 1, "ok": False, "err": {"code": "unsupported_version", "msg": "this toy needs a newer app", "min": 2, "max": 2}})
msg("status_get_req", "app", "", {"t": "req", "id": 2, "op": "status.get"})
msg("status_get_req_as_id_1", "app", "NEGATIVE: a request other than hello as the first message of a connection (an app bug). The toy answers nothing and drops the link", {"t": "req", "id": 1, "op": "status.get"})
msg("status_get_res", "toy", "M2 status: who it is, how its battery is. unit and fw must equal hello's", {"t": "res", "id": 2, "ok": True, "r": STATUS_R})
msg("status_get_res_charging", "toy", "On its charger. pct is still an estimate; show 'charging', not a number", {"t": "res", "id": 2, "ok": True, "r": dict(STATUS_R, bat={"pct": 90, "chg": True})})
msg("status_get_res_battery_unknown", "toy", "pct -1: the toy cannot tell yet (just started). Show 'unavailable'", {"t": "res", "id": 2, "ok": True, "r": dict(STATUS_R, bat={"pct": -1, "chg": False})})
msg("status_get_res_unnamed_asleep", "toy", "Creature not named yet, and asleep in its house at night (the toy itself is awake: somebody picked it up)", {"t": "res", "id": 2, "ok": True, "r": dict(STATUS_R, pet={"kind": "axolotl", "pal": 3, "name": "", "level": 1, "asleep": True})})
msg("identify_req", "app", "A development diagnostic: sent only because a developer chose Identify in a Debug build. Never repeated by the app on its own", {"t": "req", "id": 3, "op": "identify"})
msg("identify_res", "toy", "Sent when the hop has started. A phone mark shows on the toy for three seconds", {"t": "res", "id": 3, "ok": True, "r": {"hop": True}})
msg("identify_res_mark_only", "toy", "The creature cannot hop just now (asleep indoors, or a card is open). The mark still shows", {"t": "res", "id": 3, "ok": True, "r": {"hop": False}})
msg("identify_res_busy", "toy", "A second identify within five seconds of the last", {"t": "res", "id": 4, "ok": False, "err": {"code": "busy", "msg": "just did", "retry_ms": 4000}})
msg("evt_sleep_nap", "toy", "A hint, sent just before the toy drops the link to nap. It may not arrive", {"t": "evt", "seq": 1, "ev": "sleep", "d": {"why": "nap"}})
msg("evt_sleep_bedtime", "toy", "", {"t": "evt", "seq": 1, "ev": "sleep", "d": {"why": "bedtime"}})
msg("evt_sleep_off", "toy", "Switched off with its button", {"t": "evt", "seq": 1, "ev": "sleep", "d": {"why": "off"}})
msg("evt_unknown", "toy", "An event a later firmware might send. An M2 app drops it without complaint", {"t": "evt", "seq": 2, "ev": "state", "d": {"bat": {"pct": 70, "chg": False}}})
msg("err_unknown_op", "toy", "An op outside M2 (here one from the full 1.0 proposal)", {"t": "res", "id": 4, "ok": False, "err": {"code": "unknown_op", "msg": "wifi.scan"}})
msg("err_id_reused", "toy", "The same id as the last request but different contents", {"t": "res", "id": 3, "ok": False, "err": {"code": "bad_request", "why": "id_reused", "msg": "id 3 was something else"}})
msg("err_id_order", "toy", "An id lower than the last one", {"t": "res", "id": 2, "ok": False, "err": {"code": "bad_request", "why": "id_order", "msg": "ids only go up"}})
msg("err_frame", "toy", "Frames that could not be put together. id 0: the toy cannot tell which request it was", {"t": "res", "id": 0, "ok": False, "err": {"code": "bad_request", "why": "frame", "msg": "order"}})
msg("err_not_json", "toy", "A whole message that is not one JSON object with a valid envelope. id 0", {"t": "res", "id": 0, "ok": False, "err": {"code": "bad_request", "why": "json", "msg": "not JSON"}})
msg("err_too_large", "toy", "More than 256 bytes of message. id 0", {"t": "res", "id": 0, "ok": False, "err": {"code": "too_large", "msg": "256 at most", "max": TOY_ACCEPTS}})
msg("err_hello_again", "toy", "A second, different hello on a connection that already has a session", {"t": "res", "id": 4, "ok": False, "err": {"code": "bad_request", "why": "session_open", "msg": "already said hello"}})

for m in M:
    raw = compact(m["json"])
    m["bytes"] = len(raw)
    m["utf8_hex"] = raw.hex()
    assert check_message(raw) == {"message": m["json"]}, m["name"]
    assert len(raw) <= (TOY_ACCEPTS if m["from"] == "app" else TOY_SENDS), m["name"]
BY = {m["name"]: m for m in M}
def raw_of(name): return bytes.fromhex(BY[name]["utf8_hex"])


# ---------- transcripts ----------
# Every step is a small record a test can act on. The kinds ("do"):
STEP_KINDS = {
    "state": "Where things stand before the next step: link (none|connected), encrypted, bond_on_phone, bond_on_toy, subscribed, session (none|open), pairing_mode (open|closed), toy_advertising, and frames_sent {app, toy} when a transcript starts inside a session",
    "user": "A person does something: who (owner|developer), action (a fixed word), where (toy|app|ios)",
    "connect": "The app asks iOS to connect: result (ok|pending_forever)",
    "read": "The app reads a characteristic: value_hex, or att_error",
    "subscribe": "The app asks for notifications on TX: result (confirmed|failed|unknown). The app writes nothing until it is confirmed",
    "write": "The app writes one message to RX as frames_hex: message (a name in 'messages') or payload_utf8_hex (bytes that are not a message); result (confirmed|refused, with att_error); confirmation (before_answer|after_answer)",
    "write_confirmed": "iOS reports a write confirmed AFTER its answer has already arrived",
    "notify": "The toy sends one message on TX as frames_hex: delivered (true|false: false means sent by the toy and lost on the way); app_checks (what the app must compare before going on)",
    "silence": "The toy sends nothing, for ms",
    "wait": "Time passes: ms",
    "ios_error": "iOS reports an error to the app: error, and evidence (observed|none)",
    "disconnect": "who (toy|app|link) ends the link, and why (a fixed word)",
    "app_shows": "What the app may tell the person: say (a fixed word, see 'app_says')",
    "note": "For people. Carries no instruction",
}
APP_SAYS = {
    "awake_and_near": "hello answered on this connection", "napping": "the sleep hint arrived on this connection, then the link dropped",
    "out_of_contact": "the link dropped with no hint, or the toy cannot be found", "update_the_app": "no shared protocol major",
    "pairing_did_not_finish": "a pairing attempt failed, was cancelled or timed out: 'Pairing didn't finish.' Never asked again automatically",
    "pairing_closed_wait": "three failed attempts: the toy will not open pairing for five minutes",
    "identify_unknown": "an identify was sent and no answer came: 'Could not confirm'. Nothing is sent again without a person",
    "bond_removed_on_toy": "iOS reported that the toy removed its pairing: walk the owner through Forget This Device, then pair again",
    "bond_may_be_stale": "suspected only: pairing may need to be removed on one side. Say so as a possibility",
    "could_not_start": "the link could not be made ready (subscription failed, or the toy ended it)",
}
def T_state(note="", **kw):  return dict({"do": "state"}, **kw, note=note)
def T_user(who, action, where, note=""):  return {"do": "user", "who": who, "action": action, "where": where, "note": note}
def T_read(ch, hex_value, note=""):  return {"do": "read", "who": "app", "char": ch, "value_hex": hex_value, "note": note}
def T_read_fail(ch, att_error, note=""):  return {"do": "read", "who": "app", "char": ch, "att_error": att_error, "note": note}
def T_note(text):  return {"do": "note", "text": text}
def T_sub(result="confirmed", note=""):  return {"do": "subscribe", "who": "app", "char": "tx", "result": result, "note": note}
def T_gap(ms, note=""):  return {"do": "wait", "ms": ms, "note": note}
def T_silence(ms, note=""):  return {"do": "silence", "who": "toy", "ms": ms, "note": note}
def T_drop(who, why, note=""):  return {"do": "disconnect", "who": who, "why": why, "note": note}
def T_connect(note="", result="ok"):  return {"do": "connect", "who": "app", "result": result, "note": note}
def T_shows(say, note=""):
    assert say in APP_SAYS, say
    return {"do": "app_shows", "say": say, "note": note}
def T_ios(error, evidence, note=""):  return {"do": "ios_error", "who": "ios", "error": error, "evidence": evidence, "note": note}

class Session:
    """Counts frame msg_ids for each direction, as one connection does. Request ids and frame msg_ids are
    separate things: a request sent twice keeps its request id and gets a new frame msg_id each time."""
    def __init__(self, att_payload, app_mid=0, toy_mid=0):
        self.att, self.app_mid, self.toy_mid, self.steps = att_payload, app_mid, toy_mid, []
    def app(self, name, note="", confirmation="before_answer"):
        fl = frames(self.app_mid, raw_of(name), min(self.att, FRAME_CAP)); self.app_mid = (self.app_mid + 1) & 255
        self.steps.append({"do": "write", "who": "app", "char": "rx", "message": name, "frames_hex": [f.hex() for f in fl], "result": "confirmed", "confirmation": confirmation, "note": note})
    def app_raw(self, label, raw, note=""):
        fl = frames(self.app_mid, raw, min(self.att, FRAME_CAP)); self.app_mid = (self.app_mid + 1) & 255
        self.steps.append({"do": "write", "who": "app", "char": "rx", "payload": label, "payload_utf8_hex": raw.hex(), "frames_hex": [f.hex() for f in fl], "result": "confirmed", "confirmation": "before_answer", "note": note})
    def toy(self, name, note="", delivered=True, checks=None):
        fl = frames(self.toy_mid, raw_of(name), min(self.att, FRAME_CAP)); self.toy_mid = (self.toy_mid + 1) & 255
        st = {"do": "notify", "who": "toy", "char": "tx", "message": name, "frames_hex": [f.hex() for f in fl], "delivered": delivered, "note": note}
        if checks: st["app_checks"] = checks
        self.steps.append(st)
    def add(self, *steps): self.steps.extend(steps)
    def open(self, info_hex, note="iOS encrypts from the stored bond: no sheet"):
        """What every later connection begins with: connect, Info (unit masked), Gate, subscribe."""
        self.add(T_connect(note), T_read("info", info_hex, "Read on every connection, before anything protected. Unit zeros: pairing is closed"),
                 T_read("gate", gate["hex"], "Protected and bonded"), T_sub("confirmed", "Subscribe on every connection, and wait for the confirmation before writing"))
    def hello_status(self, hello_res="hello_res_after_nap"):
        self.app("hello_req", "id 1: a new connection is a new session")
        self.toy(hello_res, "", checks=HELLO_CHECKS)
        self.add(T_shows("awake_and_near"))
        self.app("status_get_req"); self.toy("status_get_res", "", checks=STATUS_CHECKS)

INFO = {e["name"]: e["hex"] for e in info["examples"]}
HELLO_CHECKS = ["unit_is_the_toy_expected", "role_is_owner", "proto_major_shared", "caps_known"]
STATUS_CHECKS = ["unit_equals_hello", "fw_equals_hello"]
IN_SESSION = dict(link="connected", encrypted=True, bond_on_phone=True, bond_on_toy=True, subscribed=True, session="open", pairing_mode="closed")

def first_contact(att):
    s = Session(att)
    s.add(T_state("A toy that is set up, has never had a phone, and is silent", link="none", encrypted=False, bond_on_phone=False, bond_on_toy=False, subscribed=False, session="none", pairing_mode="closed", toy_advertising=False),
          T_user("owner", "open_phone_menu", "toy", "Menu, the cog, Phone. Pairing mode opens for two minutes. The toy advertises as 'Companion 0A1B2C'"),
          T_user("owner", "choose_toy_by_name", "app", "The app scans for the service UUID; the owner matches the name's last six characters to the toy's screen"),
          T_connect("No security yet"),
          T_read("info", INFO["pairing_open"], "Open to anyone. Major 1 is shared: carry on. The unit matches the name"),
          T_read_fail("gate", "0x05", "Insufficient authentication. iOS shows its passkey sheet; the toy shows 004217 (six digits, leading zeros kept). The app need not see this failure as a separate event: iOS may simply hold the read until pairing ends"),
          T_user("owner", "type_code", "ios", "LE Secure Connections, passkey entry, bonding. Pairing mode closes on the toy at once; the name becomes 'Companion' and Info's unit reads zeros from now on"),
          T_read("gate", gate["hex"], "Over the bonded link: proof the link is protected"),
          T_sub("confirmed", "Wait for the subscription to be confirmed before writing anything"))
    s.app("hello_req"); s.toy("hello_res", "role owner; unit as on the toy's screen", checks=HELLO_CHECKS)
    s.add(T_shows("awake_and_near"))
    s.app("status_get_req"); s.toy("status_get_res", "Only after this may identify be offered", checks=STATUS_CHECKS)
    s.add(T_user("developer", "debug_identify", "app", "A development diagnostic, in Debug builds only: does the link reach the toy in hand?"))
    s.app("identify_req"); s.toy("identify_res", "One hop on this toy and no other")
    return s.steps

def nap_and_return():
    s = Session(182, toy_mid=3)
    s.add(T_state("In a session like first_contact; hello, status and identify are done. The toy has been left alone", frames_sent={"app": 3, "toy": 3}, **IN_SESSION))
    s.toy("evt_sleep_nap", "A hint. About 200 ms later the toy drops the link")
    s.add(T_drop("toy", "nap", "The app arms connect() on the stored peripheral again"), T_shows("napping", "Because the hint arrived on this connection"),
          T_gap(2400000, "40 minutes. No radio on the toy. Nothing the phone does reaches it"),
          T_user("owner", "pick_up_toy", "toy", "It wakes and advertises as 'Companion'. iOS completes the pending connect"))
    r = Session(182); r.open(INFO["bonded_awake"]); r.hello_status()
    return s.steps + r.steps

def missed_hint():
    s = Session(182)
    s.add(T_state("In a session. The toy naps, but its sleep hint is lost (out of range, or the radio was busy)", frames_sent={"app": 2, "toy": 2}, **IN_SESSION),
          T_drop("link", "supervision_timeout", "On the phone, 6 seconds after the last packet"),
          T_shows("out_of_contact", "NOT 'napping': no hint arrived. The app arms connect() again"),
          T_gap(900000, "15 minutes"))
    r = Session(182); r.open(INFO["bonded_awake"]); r.hello_status()
    return s.steps + r.steps

def restarted():
    s = Session(182)
    s.add(T_state("The toy restarted while out of contact (battery ran out, an update, a reset button). The app holds status from before", link="none", encrypted=False, bond_on_phone=True, bond_on_toy=True, subscribed=False, session="none", pairing_mode="closed", toy_advertising=True))
    s.open(INFO["bonded_awake"])
    s.app("hello_req"); s.toy("hello_res_after_restart", "boot went from 71 to 72: forget anything held from before, then read status afresh", checks=HELLO_CHECKS + ["boot_changed_forget_what_was_held"])
    s.app("status_get_req"); s.toy("status_get_res", "", checks=STATUS_CHECKS)
    return s.steps

def lost_identify_reply():
    s = Session(182, app_mid=2, toy_mid=2)
    s.add(T_state("In a session; hello and status are done (request ids 1 and 2)", frames_sent={"app": 2, "toy": 2}, **IN_SESSION),
          T_user("developer", "debug_identify", "app"))
    s.app("identify_req", "The toy receives it and starts the hop")
    s.add(T_drop("link", "supervision_timeout", "The link drops before any answer reaches the app. Whether the toy sent one is not known to the app. The request is over: nothing from this connection is waited for any longer"),
          T_shows("identify_unknown", "The app does NOT send identify again: not on the timeout, not on reconnecting"))
    r = Session(182); r.open(INFO["bonded_awake"]); r.hello_status()
    r.add(T_note("Only a new, deliberate action sends another identify, as request id 3 of the new session."))
    return s.steps + r.steps

def same_id_retry():
    s = Session(182, app_mid=2, toy_mid=2)
    s.add(T_state("In a session; request ids 1 and 2 are done. The link stays up", frames_sent={"app": 2, "toy": 2}, **IN_SESSION),
          T_user("developer", "debug_identify", "app"))
    s.app("identify_req", "Request id 3, in frame msg_id 2. The toy hops")
    s.toy("identify_res", "SENT by the toy in frame msg_id 2, and lost on the way", delivered=False)
    s.add(T_gap(5000, "No answer in 5 seconds"), T_shows("identify_unknown", "The app sends nothing by itself"),
          T_user("developer", "check_again", "app", "An explicit choice, on the same connection: ask what became of that identify"))
    s.app("identify_req", "The SAME request id (3) and the same contents, as a new message: frame msg_id 3")
    s.toy("identify_res", "The remembered answer, framed afresh as frame msg_id 3. No second hop")
    s.add(T_note("Request ids and frame msg_ids count separately. Had the app sent request id 3 with different contents, the answer would be err_id_reused. After a disconnect there is no asking again: a new visit needs a new action."))
    return s.steps

def bystander():
    return [T_state("A phone that never paired; an awake, bonded toy advertising as 'Companion'", link="none", encrypted=False, bond_on_phone=False, bond_on_toy=True, subscribed=False, session="none", pairing_mode="closed", toy_advertising=True),
            T_connect("Allowed: anyone may connect"),
            T_read("info", INFO["bonded_awake"], "Open to anyone. The unit is zeros: this phone learns nothing that names the toy"),
            T_read_fail("gate", "0x05", "Insufficient authentication. If the phone now tries to pair, the toy shows no code and drops the link. The owner's bond is not touched"),
            T_sub("unknown", "May succeed or fail at the Bluetooth level, depending on the toy's stack. A subscription conveys no authority: the toy sends nothing on TX to this link, ever"),
            {"do": "write", "who": "app", "char": "rx", "message": "hello_req", "frames_hex": [f.hex() for f in frames(0, raw_of("hello_req"), 182)], "result": "refused", "att_error": "0x05", "note": "Refused by the toy's stack. Not delivered to the toy's message handling"},
            T_silence(5000, "Nothing on TX"),
            T_drop("toy", "not_protected", "Five seconds after connecting, because the link never became protected")]

def stale_toy_forgot():
    return [T_state("The toy's bond was removed (Phone, Remove on the toy; a gift-wrap reset; a reflash). The iPhone still holds its half. A toy with no bond and pairing closed does not advertise", link="none", encrypted=False, bond_on_phone=True, bond_on_toy=False, subscribed=False, session="none", pairing_mode="closed", toy_advertising=False),
            T_connect("The app's pending connect never completes: there is nothing to connect to", result="pending_forever"),
            T_shows("out_of_contact", "All the app knows. It cannot tell a forgotten bond from a toy left in a drawer"),
            T_user("owner", "open_phone_menu", "toy", "Pairing mode opens; the toy advertises as 'Companion 0A1B2C'"),
            T_connect("iOS tries to encrypt with keys the toy no longer has"),
            T_read("info", INFO["pairing_open"], "Flag 4 (a phone is bonded) is clear. That says nothing about THIS phone by itself: Info is the same for everybody"),
            T_ios("CBError.peerRemovedPairingInformation", "observed", "On the protected read. This, and only this, is evidence that the toy removed the bond"),
            T_drop("app", "stale_bond", "The app stops retrying"),
            T_shows("bond_removed_on_toy", "Settings, Bluetooth, (i), Forget This Device; then first_contact")]

def stale_suspected():
    return [T_state("As stale_bond_toy_forgot, but iOS reports nothing specific", link="none", encrypted=False, bond_on_phone=True, bond_on_toy=False, subscribed=False, session="none", pairing_mode="open", toy_advertising=True),
            T_connect(),
            T_read("info", INFO["pairing_open"], "Pairing is open on a toy this app remembers as paired"),
            T_ios("CBATTError.insufficientEncryption", "none", "Or a generic failure, or no sheet at all. Not proof of anything"),
            T_drop("app", "could_not_protect", "No loop: the app does not read Gate again by itself"),
            T_shows("bond_may_be_stale", "A suspicion, worded as one")]

def stale_phone_forgot():
    return [T_state("The owner chose Forget This Device on the iPhone. The toy still holds its half, is awake, and advertises as 'Companion'", link="none", encrypted=False, bond_on_phone=False, bond_on_toy=True, subscribed=False, session="none", pairing_mode="closed", toy_advertising=True),
            T_connect("No keys on the phone: the link is not encrypted"),
            T_read("info", INFO["bonded_awake"], "Flag 4 says some phone is bonded, flag 2 says pairing is closed, and this phone has no bond: the app tells the owner to open Phone on the toy and choose Remove, then pair again"),
            T_drop("app", "no_bond_here", "The app does not read Gate: that would ask a toy with pairing closed to pair. If it did, the toy shows no code and drops the link, and the toy's bond must still be there afterwards (bench H5)"),
            T_shows("bond_may_be_stale")]

def incompatible():
    return [T_state("Pairing mode is open on a toy whose firmware speaks only major 2", link="none", encrypted=False, bond_on_phone=False, bond_on_toy=False, subscribed=False, session="none", pairing_mode="open", toy_advertising=True),
            T_connect(),
            T_read("info", INFO["incompatible_pairing_open"], "Majors 2 to 2; the app speaks 1. No overlap"),
            T_drop("app", "incompatible", "Without reading Gate, so no code is ever asked for"),
            T_shows("update_the_app")]

def pre_hello():
    s = Session(182)
    s.add(T_state("A bonded phone, an awake toy, no link", link="none", encrypted=False, bond_on_phone=True, bond_on_toy=True, subscribed=False, session="none", pairing_mode="closed", toy_advertising=True))
    s.open(INFO["bonded_awake"])
    s.app("status_get_req_as_id_1", "A request before hello (a bug in the app)")
    s.add(T_silence(0, "No answer of any kind: before a session the toy says nothing on TX, not even an error"),
          T_drop("toy", "no_session", "At once"), T_shows("could_not_start"))
    return s.steps

def malformed_pre_hello():
    s = Session(182)
    s.add(T_state("As request_before_hello", link="none", encrypted=False, bond_on_phone=True, bond_on_toy=True, subscribed=False, session="none", pairing_mode="closed", toy_advertising=True))
    s.open(INFO["bonded_awake"])
    s.app_raw("not_json", b'{"t":"req","id":1,', "Bytes that are not a message, as the first thing written")
    s.add(T_silence(0, "No answer, not even the id 0 error a session would get"), T_drop("toy", "no_session", "At once"), T_shows("could_not_start"))
    return s.steps

def hello_unsupported():
    s = Session(182)
    s.add(T_state("A bonded phone; Info looked compatible", link="none", encrypted=False, bond_on_phone=True, bond_on_toy=True, subscribed=False, session="none", pairing_mode="closed", toy_advertising=True))
    s.open(INFO["future_major_2_and_1"])
    s.app("hello_req")
    s.toy("hello_res_unsupported", "The only thing a toy may send before a session: a direct answer to a well-formed first hello. No session is opened")
    s.add(T_drop("toy", "unsupported_version", "Right after the answer"), T_shows("update_the_app"))
    return s.steps

def subscription_failed():
    s = Session(182)
    s.add(T_state("A bonded phone, an awake toy", link="none", encrypted=False, bond_on_phone=True, bond_on_toy=True, subscribed=False, session="none", pairing_mode="closed", toy_advertising=True),
          T_connect(), T_read("info", INFO["bonded_awake"]), T_read("gate", gate["hex"]),
          T_sub("failed", "iOS reports an error for the subscription, or never confirms it within the app's own bound"),
          T_note("Nothing is written to RX: with no confirmed subscription the app could not hear an answer."),
          T_drop("app", "subscribe_failed"), T_shows("could_not_start"))
    return s.steps

def restored_link():
    s = Session(182)
    s.add(T_state("iOS relaunched the app and handed back a peripheral that is ALREADY connected (state restoration). The app holds no session, and cannot know what the toy holds", link="connected", encrypted=True, bond_on_phone=True, bond_on_toy=True, subscribed="unknown", session="none", pairing_mode="closed"),
          T_drop("app", "restored", "Before sending anything"))
    r = Session(182); r.open(INFO["bonded_awake"], "A fresh connection"); r.hello_status()
    return s.steps + r.steps

def early_reply():
    s = Session(182)
    s.add(T_state("A bonded phone, an awake toy", link="none", encrypted=False, bond_on_phone=True, bond_on_toy=True, subscribed=False, session="none", pairing_mode="closed", toy_advertising=True))
    s.open(INFO["bonded_awake"])
    s.app("hello_req", "The app is ready for the answer BEFORE it writes", confirmation="after_answer")
    s.toy("hello_res_after_nap", "Arrives before iOS has confirmed the write", checks=HELLO_CHECKS)
    s.add({"do": "write_confirmed", "who": "ios", "message": "hello_req", "note": "Only now. The answer already in hand is the answer; the 5-second deadline is not started, since nothing is being waited for"})
    s.app("status_get_req"); s.toy("status_get_res", "", checks=STATUS_CHECKS)
    return s.steps

def wrong_code():
    return [T_state("As first_contact up to the passkey sheet: pairing mode open, the toy showing six digits", link="connected", encrypted=False, bond_on_phone=False, bond_on_toy=False, subscribed=False, session="none", pairing_mode="open"),
            T_user("owner", "type_wrong_code", "ios"),
            T_ios("pairing failed", "observed", "The read of Gate fails"),
            T_drop("toy", "pairing_failed", "One failed attempt is counted: one per attempt, never per callback, per Gate read or per bystander's connection. Pairing mode stays open; the next attempt gets six new digits"),
            T_shows("pairing_did_not_finish", "No automatic second prompt: the app waits for the owner")]

def pairing_cancelled():
    return [T_state("As wrong_code", link="connected", encrypted=False, bond_on_phone=False, bond_on_toy=False, subscribed=False, session="none", pairing_mode="open"),
            T_user("owner", "cancel_code_sheet", "ios", "Or does nothing for the 30 seconds Bluetooth allows"),
            T_ios("pairing failed", "observed", "The toy's stack cannot tell this from a wrong code"),
            T_drop("toy", "pairing_failed", "Counted as one failed attempt, like a wrong code"),
            T_shows("pairing_did_not_finish", "The same words. Remaining attempts are shown only if the app knows them")]

def three_failed():
    return [T_state("Two attempts have failed since pairing mode was opened", link="connected", encrypted=False, bond_on_phone=False, bond_on_toy=False, subscribed=False, session="none", pairing_mode="open"),
            T_user("owner", "type_wrong_code", "ios"),
            T_ios("pairing failed", "observed"),
            T_drop("toy", "pairing_failed", "The third. The toy closes pairing mode, stops advertising, and will not open it again for five minutes"),
            T_shows("pairing_closed_wait"),
            T_user("owner", "open_phone_menu", "toy", "Within the five minutes: the toy says when it can be opened again, and does not advertise"),
            T_connect("Nothing to connect to", result="pending_forever")]

transcripts = [
    {"name": "first_contact", "att_payload": 182, "covers": "Discover, read Info, the protected read that asks for the code, pair, hello, status, one diagnostic identify", "steps": first_contact(182)},
    {"name": "first_contact_smallest_link", "att_payload": 20, "covers": "The same at ATT payload 20 (MTU 23): hello is %d frames up and %d down, the status answer %d" % (len(frames(0, raw_of("hello_req"), 20)), len(frames(0, raw_of("hello_res"), 20)), len(frames(0, raw_of("status_get_res"), 20))), "steps": first_contact(20)},
    {"name": "nap_and_return", "att_payload": 182, "covers": "The sleep hint, the drop, a real nap, reconnecting without a code, Info and Gate again, a fresh hello and status", "steps": nap_and_return()},
    {"name": "missed_sleep_hint", "att_payload": 182, "covers": "A drop with no hint must not be shown as a nap", "steps": missed_hint()},
    {"name": "toy_restarted", "att_payload": 182, "covers": "boot changed between sessions", "steps": restarted()},
    {"name": "lost_identify_reply", "att_payload": 182, "covers": "A request ends with its connection; identify is never sent again automatically", "steps": lost_identify_reply()},
    {"name": "same_id_retry", "att_payload": 182, "covers": "An answer sent and lost; a person's explicit check with the same request id on the same connection gets the remembered answer in a new frame msg_id", "steps": same_id_retry()},
    {"name": "early_reply", "att_payload": 182, "covers": "An answer that arrives before the write's confirmation", "steps": early_reply()},
    {"name": "restored_link", "att_payload": 182, "covers": "A link handed back already connected: disconnect and start over", "steps": restored_link()},
    {"name": "subscription_failed", "att_payload": 182, "covers": "No confirmed subscription, so nothing is written", "steps": subscription_failed()},
    {"name": "request_before_hello", "att_payload": 182, "covers": "Anything but hello first: silence, then the toy drops the link", "steps": pre_hello()},
    {"name": "malformed_before_hello", "att_payload": 182, "covers": "Broken bytes first: the same silence and drop", "steps": malformed_pre_hello()},
    {"name": "hello_unsupported_version", "att_payload": 182, "covers": "A well-formed first hello the toy cannot serve: one direct answer, then the drop; no session", "steps": hello_unsupported()},
    {"name": "unpaired_bystander", "att_payload": 182, "covers": "What a phone that never paired can and cannot do with an awake, bonded toy", "steps": bystander()},
    {"name": "stale_bond_toy_forgot", "att_payload": 182, "covers": "The iPhone holds a bond the toy has removed: silence until pairing is opened on the toy, then an observed error", "steps": stale_toy_forgot()},
    {"name": "stale_bond_suspected", "att_payload": 182, "covers": "The same with no specific error from iOS: a suspicion only", "steps": stale_suspected()},
    {"name": "stale_bond_phone_forgot", "att_payload": 182, "covers": "The toy holds a bond the iPhone has removed", "steps": stale_phone_forgot()},
    {"name": "incompatible_firmware", "att_payload": 182, "covers": "Stopping before pairing", "steps": incompatible()},
    {"name": "wrong_code", "att_payload": 182, "covers": "A failed pairing attempt", "steps": wrong_code()},
    {"name": "pairing_cancelled", "att_payload": 182, "covers": "Cancelled or timed out: the same as a wrong code, on both sides", "steps": pairing_cancelled()},
    {"name": "three_failed_attempts", "att_payload": 182, "covers": "The third failure closes pairing for five minutes", "steps": three_failed()},
]


# ---------- framing vectors ----------
ok_req = compact({"t": "req", "id": 2, "op": "status.get"})
ok_res = raw_of("status_get_res")
V = []
def vec(name, direction, note, items, expect, max_message=None):
    """items: frames as bytes, or (bytes, at_ms). expect: list of outcomes in the order the receiver reports them."""
    fr = [(i, 0) if isinstance(i, bytes) else i for i in items]
    mm = max_message or (TOY_ACCEPTS if direction == "app_to_toy" else TOY_SENDS)
    rx = Receiver(mm)
    got = [o for o in (rx.feed(f, at) for f, at in fr) if o is not None]
    assert got == expect, (name, got, expect)
    V.append({"name": name, "direction": direction, "note": note, "max_message": mm,
              "frames": [{"hex": f.hex(), "at_ms": at} for f, at in fr], "expect": expect})

three = frames(9, ok_res, 60)
assert len(three) == 3
vec("one_frame", "app_to_toy", "A whole request in one frame", frames(0, ok_req, 182), [{"message": json.loads(ok_req)}])
vec("three_frames", "toy_to_app", "", three, [{"message": json.loads(ok_res)}])
vec("uneven_frames", "toy_to_app", "Frames need not be full or equal: 5, then 40, then the rest", [bytes([4, 0, 3]) + ok_res[:5], bytes([4, 1, 3]) + ok_res[5:45], bytes([4, 2, 3]) + ok_res[45:]], [{"message": json.loads(ok_res)}])
vec("msg_id_wraps", "app_to_toy", "msg_id 255 is followed by 0", frames(255, ok_req, 182) + frames(0, compact({"t": "req", "id": 3, "op": "identify"}), 182),
    [{"message": json.loads(ok_req)}, {"message": {"t": "req", "id": 3, "op": "identify"}}])
vec("header_only_two_bytes", "app_to_toy", "Shorter than the header", [bytes([0, 0])], [{"discard": "header"}])
vec("count_zero", "app_to_toy", "", [bytes([0, 0, 0]) + ok_req], [{"discard": "count_zero"}])
vec("index_not_below_count", "app_to_toy", "", [bytes([0, 1, 1]) + ok_req], [{"discard": "index"}])
vec("empty_piece", "app_to_toy", "A frame must carry at least one byte of message", [bytes([0, 0, 2]), bytes([0, 1, 2]) + ok_req], [{"discard": "empty_piece"}, {"discard": "not_first"}])
vec("starts_in_the_middle", "toy_to_app", "The first frame seen is not index 0 (the start was lost)", three[1:], [{"discard": "not_first"}, {"discard": "not_first"}])
vec("frame_missing", "toy_to_app", "Index 1 never arrived", [three[0], three[2]], [{"discard": "order"}])
vec("frame_twice", "toy_to_app", "Index 0 twice with the same msg_id", [three[0], three[0], three[1], three[2]], [{"discard": "order"}, {"discard": "not_first"}, {"discard": "not_first"}])
vec("count_changes", "toy_to_app", "", [three[0], bytes([9, 1, 4]) + three[1][3:]], [{"discard": "count_changed"}])
vec("msg_id_changes_midway", "toy_to_app", "A different msg_id at an index other than 0", [three[0], bytes([10, 1, 3]) + three[1][3:], three[2]], [{"discard": "msg_id_changed"}, {"discard": "not_first"}])
vec("new_message_replaces_partial", "toy_to_app", "A new message may begin (index 0, new msg_id) while another is incomplete: the old one is dropped silently, the new one is taken",
    [three[0], three[1]] + frames(10, raw_of("evt_sleep_nap"), 182), [{"message": BY["evt_sleep_nap"]["json"]}])
def padded(total):
    """A valid request of exactly `total` bytes."""
    head, tail = b'{"t":"req","id":2,"op":"status.get","a":{"pad":"', b'"}}'
    raw = head + b"x" * (total - len(head) - len(tail)) + tail
    assert len(raw) == total
    return raw
vec("too_large_for_the_toy", "app_to_toy", "257 bytes of message: thrown away at the frame that goes over", frames(0, padded(TOY_ACCEPTS + 1), 182), [{"discard": "too_large"}])
vec("exactly_the_limit", "app_to_toy", "256 bytes of message is accepted", frames(0, padded(TOY_ACCEPTS), 182), [{"message": json.loads(padded(TOY_ACCEPTS))}])
vec("frame_over_253_bytes", "app_to_toy", "No frame is longer than 253 bytes", [bytes([0, 0, 1]) + b"x" * 251], [{"discard": "frame_too_long"}])
vec("next_frame_too_late", "toy_to_app", "5 seconds of silence inside a message: the part held is dropped, and the late frame is not the start of anything",
    [(three[0], 0), (three[1], 4999), (three[2], 9999)], [{"discard": "late"}])
vec("late_then_fresh_start", "toy_to_app", "After the same silence a new message starting at index 0 is fine", [(three[0], 0)] + [(f, 6000) for f in three], [{"message": json.loads(ok_res)}])
vec("bad_utf8", "app_to_toy", "The bytes are put together first and decoded afterwards", frames(0, b'{"t":"req","id":2,"op":"\xff\xfe"}', 182), [{"discard": "utf8"}])
accent = compact({"t": "evt", "seq": 3, "ev": "x", "d": {"s": "é"}})
cut = accent.index("é".encode()) + 1          # between the two bytes of the letter
vec("utf8_split_across_frames", "toy_to_app", "A two-byte letter cut in half by the framing is still one valid message once joined",
    [bytes([1, 0, 2]) + accent[:cut], bytes([1, 1, 2]) + accent[cut:]], [{"message": {"t": "evt", "seq": 3, "ev": "x", "d": {"s": "é"}}}])

MV = []
def mvec(name, note, raw, expect):
    assert check_message(raw) == expect, (name, check_message(raw))
    MV.append({"name": name, "note": note, "utf8_hex": raw.hex(), "text": raw.decode("utf-8", "replace"), "expect": expect})

mvec("spacing_and_order_do_not_matter", "Spaces, line breaks and key order are free", b'{ "op" : "status.get",\n  "id" : 2, "t" : "req" }', {"message": {"t": "req", "id": 2, "op": "status.get"}})
mvec("unknown_keys_are_ignored", "A key the receiver does not know is carried and ignored, at any depth", b'{"t":"req","id":2,"op":"status.get","a":{"later":1},"x":[1,2]}', {"message": {"t": "req", "id": 2, "op": "status.get", "a": {"later": 1}, "x": [1, 2]}})
mvec("not_json", "", b'{"t":"req","id":2,', {"discard": "json"})
mvec("an_array", "One object, nothing else", b'[{"t":"req","id":2,"op":"status.get"}]', {"discard": "not_object"})
mvec("two_objects", "", b'{"t":"req","id":2,"op":"status.get"}{"t":"req","id":3,"op":"identify"}', {"discard": "json"})
mvec("same_key_twice", "Refused, not 'last one wins': two readers must never see two different requests", b'{"t":"req","id":2,"id":3,"op":"status.get"}', {"discard": "duplicate_key"})
mvec("same_key_twice_inside", "", b'{"t":"req","id":2,"op":"status.get","a":{"k":1,"k":2}}', {"discard": "duplicate_key"})
mvec("no_kind", "", b'{"id":2,"op":"status.get"}', {"discard": "envelope"})
mvec("unknown_kind", "", b'{"t":"ask","id":2,"op":"status.get"}', {"discard": "envelope"})
mvec("request_id_zero", "0 is kept for answers the toy cannot match to a request", b'{"t":"req","id":0,"op":"status.get"}', {"discard": "envelope"})
mvec("id_as_text", "", b'{"t":"req","id":"2","op":"status.get"}', {"discard": "envelope"})
mvec("id_with_a_fraction", "Every number is a whole number written as an integer", b'{"t":"req","id":2.5,"op":"status.get"}', {"discard": "number"})
mvec("id_integral_looking_decimal", "2.0 is not an integer token, whatever its value", b'{"t":"req","id":2.0,"op":"status.get"}', {"discard": "number"})
mvec("id_with_an_exponent", "Nor is 2e0", b'{"t":"req","id":2e0,"op":"status.get"}', {"discard": "number"})
mvec("id_too_big", "Past the range of any number in a message", b'{"t":"req","id":2147483648,"op":"status.get"}', {"discard": "number"})
mvec("fraction_deep_in_an_unknown_key", "The number rule holds at every depth, inside keys the receiver ignores too", b'{"t":"req","id":2,"op":"status.get","a":{"later":{"x":[1,2.5]}}}', {"discard": "number"})
mvec("number_out_of_range_in_an_unknown_key", "", b'{"t":"req","id":2,"op":"status.get","x":4294967296}', {"discard": "number"})
mvec("negative_number_in_an_unknown_key", "Whole and in range: carried and ignored", b'{"t":"req","id":2,"op":"status.get","x":-5}', {"message": {"t": "req", "id": 2, "op": "status.get", "x": -5}})
mvec("null_for_a_known_key", "There is no null in M2: a key that is absent means 'not said'", b'{"t":"req","id":2,"op":"status.get","a":null}', {"discard": "null"})
mvec("null_deep_in_an_unknown_key", "At every depth", b'{"t":"req","id":2,"op":"status.get","x":[{"y":null}]}', {"discard": "null"})
mvec("same_key_twice_deep_in_an_unknown_key", "At every depth", b'{"t":"req","id":2,"op":"status.get","x":[{"k":1,"k":2}]}', {"discard": "duplicate_key"})
mvec("op_of_24_characters", "An op is 1 to 24 characters. (The toy then answers unknown_op: that is the next layer)", b'{"t":"req","id":2,"op":"abcdefghijklmnopqrstuvwx"}', {"message": {"t": "req", "id": 2, "op": "abcdefghijklmnopqrstuvwx"}})
mvec("op_of_25_characters", "", b'{"t":"req","id":2,"op":"abcdefghijklmnopqrstuvwxy"}', {"discard": "envelope"})
mvec("op_empty", "", b'{"t":"req","id":2,"op":""}', {"discard": "envelope"})
mvec("non_ascii_text_in_an_unknown_key", "Letters outside ASCII are fine in a message. Plain ASCII is a rule of particular known fields (a creature's name), checked where those fields are read", '{"t":"req","id":2,"op":"status.get","x":"\u00e9t\u00e9 é"}'.encode("utf-8"), {"message": {"t": "req", "id": 2, "op": "status.get", "x": "été é"}})
mvec("id_at_the_top", "", b'{"t":"req","id":2147483647,"op":"status.get"}', {"message": {"t": "req", "id": 2147483647, "op": "status.get"}})
mvec("args_not_an_object", "", b'{"t":"req","id":2,"op":"status.get","a":[]}', {"discard": "envelope"})
mvec("answer_without_ok", "", b'{"t":"res","id":2,"r":{}}', {"discard": "envelope"})
mvec("failure_with_id_zero", "The only message that may carry id 0", raw_of("err_frame"), {"message": BY["err_frame"]["json"]})
mvec("success_with_id_zero", "", b'{"t":"res","id":0,"ok":true,"r":{}}', {"discard": "envelope"})
mvec("event_without_seq", "", b'{"t":"evt","ev":"sleep","d":{"why":"nap"}}', {"discard": "envelope"})

doc = {
    "about": "Fixtures for the M2 (first contact) profile of the PROPOSED Companion Link protocol. Generated by integration/tools/make_m2_fixtures.py; see integration/M2_PROFILE.md. The unit, names and codes are made up. Compare messages by value, frames by bytes.",
    "profile": {"revision": 3, "protocol": [1, 0], "status": "proposed for the app engineer's final acceptance"},
    "transcript_steps": STEP_KINDS,
    "app_says": APP_SAYS,
    "advertising": {"unit_ms": 0.625, "pairing_mode": [{"interval_units": 32, "interval_ms": 20, "for_s": 30}, {"interval_units": 244, "interval_ms": 152.5, "for_s": 90}],
                    "bonded_wake": [{"interval_units": 244, "interval_ms": 152.5, "for_s": 30}, {"interval_units": 1636, "interval_ms": 1022.5, "until": "linked or napping"}],
                    "never": ["not set up", "no bonded phone and pairing closed", "linked", "napping, asleep or off"]},
    "pairing": {"failed_attempts_before_closing": 3, "closed_for_s": 300, "pairing_mode_s": 120, "unprotected_link_dropped_after_ms": 5000, "no_hello_dropped_after_ms": 15000},
    "uuids": UUIDS,
    "limits": {"toy_accepts_message_bytes": TOY_ACCEPTS, "toy_sends_message_bytes_at_most": TOY_SENDS, "frame_bytes_at_most": FRAME_CAP, "frame_header_bytes": HEADER,
               "frame_gap_ms": GAP_MS, "request_id": [1, ID_MAX], "any_number": [INT_MIN, INT_MAX], "op_characters": [1, OP_MAX], "answer_deadline_ms": 5000, "identify_spacing_ms": 5000},
    "info": info,
    "gate": gate,
    "messages": M,
    "transcripts": transcripts,
    "framing_vectors": V,
    "message_vectors": MV,
    "discard_reasons": list(Receiver.WHY),
}

# every transcript is checked against the rules it illustrates
for t in transcripts:
    link = False; info_read = False; session = False; app_mid = toy_mid = 0; acted = True; identifies = 0
    for st in t["steps"]:
        assert st["do"] in STEP_KINDS, (t["name"], st["do"])
        d = st["do"]
        if d == "state":
            link = st.get("link") == "connected"; session = st.get("session") == "open"; info_read = link
            app_mid, toy_mid = (st.get("frames_sent") or {"app": 0, "toy": 0})["app"], (st.get("frames_sent") or {"app": 0, "toy": 0})["toy"]
        elif d == "connect":
            link = st["result"] == "ok"; info_read = False; session = False; app_mid = toy_mid = 0; identifies = 0
        elif d == "disconnect":
            link = False; session = False
        elif d == "read":
            assert link, (t["name"], "read with no link")
            if st["char"] == "info": info_read = True
            else: assert info_read, (t["name"], "Gate read before Info on this connection")
        elif d == "user":
            acted = True
        if "frames_hex" not in st:
            continue
        # frames: within the link's size, and they go back together into the message the step names
        fl = [bytes.fromhex(h) for h in st["frames_hex"]]
        assert all(len(f) <= min(t["att_payload"], FRAME_CAP) for f in fl), (t["name"], st)
        if st["who"] == "app":
            assert fl[0][0] == app_mid, (t["name"], "app frame msg_id", fl[0][0], app_mid); app_mid = (app_mid + 1) & 255
        else:
            assert fl[0][0] == toy_mid, (t["name"], "toy frame msg_id", fl[0][0], toy_mid); toy_mid = (toy_mid + 1) & 255
        if st.get("result") == "refused":
            continue
        rx = Receiver(TOY_ACCEPTS if st["who"] == "app" else TOY_SENDS)
        out = [o for o in (rx.feed(f) for f in fl) if o]
        if "payload_utf8_hex" in st:
            assert len(out) == 1 and "discard" in out[0], (t["name"], out); continue
        assert st["message"] in BY, (t["name"], "a step names a message that is not in the catalog", st["message"])
        assert len(out) == 1 and out[0] == {"message": BY[st["message"]]["json"]}, (t["name"], st["message"], out)
        m = BY[st["message"]]["json"]
        if st["who"] == "toy":
            # nothing on TX outside a session, except one direct answer to a first hello
            assert session or (m["t"] == "res" and m["id"] == 1 and st["message"].startswith("hello_res")), (t["name"], "TX before a session", st["message"])
            if st["message"].startswith("hello_res") and m["ok"]: session = True
        elif m.get("op") == "identify":
            assert session and acted, (t["name"], "identify without a person's action just before it"); acted = False
            identifies += 1
        if st["who"] == "app" and m.get("op") == "hello" and st["result"] == "confirmed":
            pass                                   # the session opens when the toy's answer says ok (above)
used = {st["message"] for t in transcripts for st in t["steps"] if "message" in st}
for e in info["examples"]:
    assert len(bytes.fromhex(e["hex"])) == 16
assert HELLO_R["unit"] == STATUS_R["unit"] == UNIT and HELLO_R["fw"] == STATUS_R["fw"] == "%d.%d.%d" % FW
assert bytes.fromhex(INFO["pairing_open"])[4:7].hex().upper() == UNIT and bytes.fromhex(INFO["bonded_awake"])[4:7] == b"\0\0\0"
assert struct.unpack_from("<H", bytes.fromhex(INFO["pairing_open"]), 12)[0] == HELLO_R["max_msg"] == TOY_ACCEPTS

with open(OUT, "w", encoding="utf-8") as f:
    json.dump(doc, f, indent=1, ensure_ascii=False)
    f.write("\n")
sizes = {m["name"]: m["bytes"] for m in M}
fc = {t["name"]: sum(len(st.get("frames_hex", [])) for st in t["steps"]) for t in transcripts}
print("wrote %s: %d messages (hello_req %d, hello_res %d, status_get_res %d bytes; largest %d), %d transcripts, %d framing vectors, %d message vectors; all checks passed"
      % (os.path.relpath(OUT), len(M), sizes["hello_req"], sizes["hello_res"], sizes["status_get_res"], max(sizes.values()), len(transcripts), len(V), len(MV)))
print("frames in first_contact: %d at ATT payload 182, %d at 20" % (fc["first_contact"], fc["first_contact_smallest_link"]))
for n in ("hello_req", "hello_res", "status_get_res"):
    print("  %s: %d frame(s) at 182, %d at 20" % (n, len(frames(0, raw_of(n), 182)), len(frames(0, raw_of(n), 20))))
