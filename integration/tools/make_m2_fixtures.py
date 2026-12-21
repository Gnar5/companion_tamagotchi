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
           "frame_too_long", "too_large", "late", "utf8", "json", "not_object", "duplicate_key", "envelope")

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
    """A whole message: UTF-8, one JSON object, no key twice at any depth, a valid envelope."""
    try:
        text = raw.decode("utf-8")
    except UnicodeDecodeError:
        return {"discard": "utf8"}

    class Dup(Exception):
        pass

    def pairs(items):
        keys = [k for k, _ in items]
        if len(keys) != len(set(keys)):
            raise Dup()
        return dict(items)
    try:
        obj = json.loads(text, object_pairs_hook=pairs)
    except Dup:
        return {"discard": "duplicate_key"}
    except ValueError:
        return {"discard": "json"}
    if not isinstance(obj, dict):
        return {"discard": "not_object"}
    if not envelope_ok(obj):
        return {"discard": "envelope"}
    return {"message": obj}


def is_int(v, lo, hi):
    return isinstance(v, int) and not isinstance(v, bool) and lo <= v <= hi


def envelope_ok(o):
    t = o.get("t")
    if t == "req":
        return is_int(o.get("id"), 1, ID_MAX) and isinstance(o.get("op"), str) and 1 <= len(o["op"]) <= 24 and isinstance(o.get("a", {}), dict)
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
    "never_seen": "A toy that is not set up (flag 1 clear) or has never been paired and has pairing closed does not advertise in M2, so its Info cannot be read.",
}
gate = {"layout": "u8 format=1, u8 reserved=0", "hex": "0100",
        "note": "Readable only over a link encrypted by a passkey bond. Anything else gets ATT error 0x05 (insufficient authentication), which is what makes iOS show its passkey sheet."}

HELLO_A = {"proto": [1, 1], "app": "0.1.0", "os": "iOS 18.2", "app_id": APP_ID, "max_msg": 4096}
HELLO_R = {"proto": 1, "minor": 0, "fw": "0.13.0", "unit": UNIT, "caps": ["status", "identify"], "max_msg": TOY_ACCEPTS,
           "role": "owner", "boot": 71, "now": 1798000000, "time_ok": True}
STATUS_R = {"unit": UNIT, "fw": "0.13.0", "pet": {"kind": "kitten", "pal": 0, "name": "Biscuit", "level": 5, "asleep": False}, "bat": {"pct": 80, "chg": False}}

M = []
def msg(name, who, note, obj):
    M.append({"name": name, "from": who, "note": note, "json": obj})
    return obj

msg("hello_req", "app", "The first request on every connection, always id 1", {"t": "req", "id": 1, "op": "hello", "a": HELLO_A})
msg("hello_res", "toy", "M2 capabilities only. max_msg is the largest message the toy accepts; the toy itself sends up to 1,024 bytes", {"t": "res", "id": 1, "ok": True, "r": HELLO_R})
msg("hello_res_after_nap", "toy", "The same toy 40 minutes later: boot unchanged, now later", {"t": "res", "id": 1, "ok": True, "r": dict(HELLO_R, now=1798002400)})
msg("hello_res_after_restart", "toy", "The toy restarted in between: boot is one higher. The app throws away anything it remembered from the session before", {"t": "res", "id": 1, "ok": True, "r": dict(HELLO_R, boot=72, now=1798002400)})
msg("hello_res_clock_unknown", "toy", "A toy that has not learned the time since it started: now is 0 and time_ok false", {"t": "res", "id": 1, "ok": True, "r": dict(HELLO_R, now=0, time_ok=False)})
msg("hello_res_unsupported", "toy", "Info looked fine but the versions do not meet after all. The app disconnects", {"t": "res", "id": 1, "ok": False, "err": {"code": "unsupported_version", "msg": "this toy needs a newer app", "min": 2, "max": 2}})
msg("status_get_req", "app", "", {"t": "req", "id": 2, "op": "status.get"})
msg("status_get_res", "toy", "M2 status: who it is, how its battery is. unit and fw must equal hello's", {"t": "res", "id": 2, "ok": True, "r": STATUS_R})
msg("status_get_res_charging", "toy", "On its charger. pct is still an estimate; show 'charging', not a number", {"t": "res", "id": 2, "ok": True, "r": dict(STATUS_R, bat={"pct": 90, "chg": True})})
msg("status_get_res_battery_unknown", "toy", "pct -1: the toy cannot tell yet (just started). Show 'unavailable'", {"t": "res", "id": 2, "ok": True, "r": dict(STATUS_R, bat={"pct": -1, "chg": False})})
msg("status_get_res_unnamed_asleep", "toy", "Creature not named yet, and asleep in its house at night (the toy itself is awake: somebody picked it up)", {"t": "res", "id": 2, "ok": True, "r": dict(STATUS_R, pet={"kind": "axolotl", "pal": 3, "name": "", "level": 1, "asleep": True})})
msg("identify_req", "app", "Sent only because a person tapped. Never repeated by the app on its own", {"t": "req", "id": 3, "op": "identify"})
msg("identify_res", "toy", "Sent when the hop has started. A phone mark shows on the toy for three seconds", {"t": "res", "id": 3, "ok": True, "r": {"hop": True}})
msg("identify_res_mark_only", "toy", "The creature cannot hop just now (asleep indoors, or a card is open). The mark still shows", {"t": "res", "id": 3, "ok": True, "r": {"hop": False}})
msg("identify_res_busy", "toy", "A second identify within five seconds of the last", {"t": "res", "id": 4, "ok": False, "err": {"code": "busy", "msg": "just did", "retry_ms": 4000}})
msg("evt_sleep_nap", "toy", "A hint, sent just before the toy drops the link to nap. It may not arrive", {"t": "evt", "seq": 1, "ev": "sleep", "d": {"why": "nap"}})
msg("evt_sleep_bedtime", "toy", "", {"t": "evt", "seq": 1, "ev": "sleep", "d": {"why": "bedtime"}})
msg("evt_sleep_off", "toy", "Switched off with its button", {"t": "evt", "seq": 1, "ev": "sleep", "d": {"why": "off"}})
msg("evt_unknown", "toy", "An event a later firmware might send. An M2 app drops it without complaint", {"t": "evt", "seq": 2, "ev": "state", "d": {"bat": {"pct": 70, "chg": False}}})
msg("err_hello_first", "toy", "Any request before hello has been answered on this connection", {"t": "res", "id": 1, "ok": False, "err": {"code": "not_authorized", "why": "hello_first", "msg": "hello first"}})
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
def T_read(ch, hex_value, note=""):  return {"do": "read", "who": "app", "char": ch, "value_hex": hex_value, "note": note}
def T_read_fail(ch, att_error, note=""):  return {"do": "read", "who": "app", "char": ch, "att_error": att_error, "note": note}
def T_note(text):  return {"do": "note", "text": text}
def T_sub(note=""):  return {"do": "subscribe", "who": "app", "char": "tx", "note": note}
def T_gap(ms, note=""):  return {"do": "wait", "ms": ms, "note": note}
def T_drop(who, note=""):  return {"do": "disconnect", "who": who, "note": note}
def T_connect(note=""):  return {"do": "connect", "who": "app", "note": note}

class Session:
    """Counts frame msg_ids for each direction, as one connection does."""
    def __init__(self, att_payload):
        self.att, self.app_mid, self.toy_mid, self.steps = att_payload, 0, 0, []
    def app(self, name, note=""):
        fl = frames(self.app_mid, raw_of(name), min(self.att, FRAME_CAP)); self.app_mid = (self.app_mid + 1) & 255
        self.steps.append({"do": "write", "who": "app", "char": "rx", "message": name, "frames_hex": [f.hex() for f in fl], "note": note})
    def toy(self, name, note=""):
        fl = frames(self.toy_mid, raw_of(name), min(self.att, FRAME_CAP)); self.toy_mid = (self.toy_mid + 1) & 255
        self.steps.append({"do": "notify", "who": "toy", "char": "tx", "message": name, "frames_hex": [f.hex() for f in fl], "note": note})
    def add(self, *steps): self.steps.extend(steps)

INFO = {e["name"]: e["hex"] for e in info["examples"]}

def first_contact(att):
    s = Session(att)
    s.add(T_note("On the toy: Menu, the cog, Phone. Pairing mode opens for two minutes; the toy shows six digits when the phone asks. It advertises as 'Companion 0A1B2C'."),
          T_note("App: scan for the service UUID. Check the name's last six characters against what the owner sees on the toy."),
          T_connect("No security yet"),
          T_read("info", INFO["pairing_open"], "Open to anyone. Major 1 is in range: carry on. The unit matches the name"),
          T_read_fail("gate", "0x05", "Insufficient authentication. iOS shows its passkey sheet; the toy shows 004217 (six digits, leading zeros kept)"),
          T_note("The owner types the code. LE Secure Connections, passkey entry, bonding. Pairing mode closes on the toy at once; the name becomes 'Companion' and Info's unit reads zeros from now on."),
          T_read("gate", gate["hex"], "The same read again, now over the bonded link: proof the link is protected"),
          T_sub("Wait for the subscription to be confirmed before writing anything"))
    s.app("hello_req"); s.toy("hello_res", "role owner; unit as on the toy's screen")
    s.app("status_get_req"); s.toy("status_get_res", "unit and fw equal hello's")
    s.add(T_note("The owner taps 'Find my toy' in the app."))
    s.app("identify_req"); s.toy("identify_res", "One hop on this toy and no other")
    return s.steps

def nap_and_return():
    s = Session(182)
    s.add(T_note("Continues a session like first_contact. The toy has been left alone."))
    s.toy_mid = 3
    s.toy("evt_sleep_nap", "A hint. About 200 ms later the toy drops the link")
    s.add(T_drop("toy", "The app arms connect() on the stored peripheral again. It shows 'napping' because the hint arrived in this connection"),
          T_gap(2400000, "40 minutes. No radio on the toy. Nothing the phone does reaches it"),
          T_note("The toy is picked up, wakes, and advertises as 'Companion'. iOS completes the pending connect."))
    r = Session(182)
    r.add(T_connect("iOS encrypts from the stored bond: no sheet"),
          T_read("gate", gate["hex"], "Protected and bonded"),
          T_sub("Subscribe again on every connection, even if iOS or the toy remembers the last one"))
    r.app("hello_req", "id 1 again: a new connection is a new session"); r.toy("hello_res_after_nap", "boot unchanged")
    r.app("status_get_req"); r.toy("status_get_res")
    return s.steps + r.steps

def missed_hint():
    s = Session(182)
    s.add(T_note("Continues a session. The toy naps, but its sleep hint is lost (out of range, or the radio was busy)."),
          T_drop("link", "Supervision timeout on the phone, 6 seconds after the last packet. The app must NOT say 'napping': it says the toy is out of contact, and arms connect() again"),
          T_gap(900000, "15 minutes"),
          T_connect("As in nap_and_return"), T_read("gate", gate["hex"]), T_sub())
    s.app("hello_req"); s.toy("hello_res_after_nap"); s.app("status_get_req"); s.toy("status_get_res")
    return s.steps

def restarted():
    s = Session(182)
    s.add(T_note("The toy restarted while out of contact (battery ran out, an update, a reset button)."),
          T_connect(), T_read("gate", gate["hex"]), T_sub())
    s.app("hello_req"); s.toy("hello_res_after_restart", "boot went from 71 to 72: forget anything held from before, then read status afresh")
    s.app("status_get_req"); s.toy("status_get_res")
    return s.steps

def lost_identify_reply():
    s = Session(182)
    s.add(T_note("In a session; hello and status are done (ids 1 and 2). The owner taps 'Find my toy'."))
    s.app_mid, s.toy_mid = 2, 2
    s.app("identify_req", "The toy hops")
    s.add(T_drop("link", "The link drops before identify_res arrives. The request is over: nothing from this connection is waited for any longer"),
          T_note("The app says it could not confirm. It does NOT send identify again by itself: that would be a second hop."),
          T_connect(), T_read("gate", gate["hex"]), T_sub())
    r = Session(182)
    r.app("hello_req"); r.toy("hello_res_after_nap"); r.app("status_get_req"); r.toy("status_get_res")
    r.add(T_note("Only if the owner taps again does a new identify go out, as id 3 of the new session."))
    return s.steps + r.steps

def same_id_retry():
    s = Session(182)
    s.add(T_note("In a session; ids 1 and 2 are done. The link stays up but an answer goes missing."))
    s.app_mid, s.toy_mid = 2, 2
    s.app("identify_req", "The toy hops and answers, but the notification is lost")
    s.add(T_gap(5000, "No answer in 5 seconds"))
    s.app("identify_req", "The SAME id and the same contents, as a new message (frame msg_id 3)")
    s.toy("identify_res", "The answer it gave before, from memory. No second hop")
    s.add(T_note("Had the app sent id 3 with different contents, the answer would be err_id_reused."))
    return s.steps

def bystander():
    return [T_note("A phone that never paired finds an awake, bonded toy advertising as 'Companion' (pairing mode closed)."),
            T_connect("Allowed: anyone may connect"),
            T_read("info", INFO["bonded_awake"], "Open to anyone. The unit is zeros: this phone learns nothing that names the toy"),
            T_read_fail("gate", "0x05", "Insufficient authentication. If the phone now tries to pair, the toy shows no code and drops the link"),
            {"do": "subscribe", "who": "app", "char": "tx", "note": "May succeed or fail at the Bluetooth level, depending on the toy's stack. Either way the toy sends nothing on TX to this link, ever"},
            {"do": "write", "who": "app", "char": "rx", "message": "hello_req", "att_error": "0x05", "frames_hex": [f.hex() for f in frames(0, raw_of("hello_req"), 182)], "note": "Refused by the toy's stack. Not delivered to the toy's message handling"},
            T_drop("toy", "Five seconds after connecting, because the link never became protected")]

def stale_toy_forgot():
    return [T_note("The toy's bond was removed (Phone, Remove on the toy; a gift-wrap reset; a reflash). The iPhone still holds its half."),
            T_connect("iOS tries to encrypt with keys the toy no longer has"),
            {"do": "fail", "who": "ios", "error": "CBError.peerRemovedPairingInformation", "note": "Strong evidence of a stale bond. The app stops retrying and walks the owner through Settings, Bluetooth, (i), Forget This Device, then pairing again from the toy's Phone menu"},
            T_note("A toy with no bond does not advertise until Phone is opened again, so after forgetting, the next thing the app sees is a toy in pairing mode: first_contact.")]

def stale_phone_forgot():
    return [T_note("The owner chose Forget This Device on the iPhone. The toy still holds its half of the bond, is awake, and advertises as 'Companion'."),
            T_connect("No keys on the phone: the link is not encrypted"),
            T_read("info", INFO["bonded_awake"], "Flag 4 says a phone is bonded, flag 2 says pairing is closed, and this phone has no bond: the app tells the owner to open Phone on the toy and choose Remove, then pair again"),
            T_read_fail("gate", "0x05", "If the app reads Gate anyway, iOS asks the toy to pair. Pairing mode is closed: the toy shows no code and drops the link"),
            T_note("To be confirmed on a board: the Bluetooth library deletes the toy's old bond as soon as a phone it knows asks to pair again. If so the toy is unpaired after this, stops advertising, and the owner only has to open Phone and pair.")]

def incompatible():
    return [T_note("Pairing mode is open on a toy whose firmware speaks only major 2."),
            T_connect(),
            T_read("info", INFO["incompatible_pairing_open"], "Majors 2 to 2; the app speaks 1. No overlap"),
            T_drop("app", "The app disconnects without reading Gate, so no code is ever asked for. It tells the owner to update the app")]

def pre_hello():
    s = Session(182)
    s.add(T_connect(), T_read("gate", gate["hex"]), T_sub())
    s.app_mid = 0
    s.steps.append({"do": "write", "who": "app", "char": "rx", "message": "status_get_req_as_id_1", "frames_hex": [f.hex() for f in frames(0, compact({"t": "req", "id": 1, "op": "status.get"}), 182)], "note": "A request before hello (a bug in the app)"})
    s.app_mid = 1
    s.toy("err_hello_first", "Refused, and nothing is revealed")
    return s.steps

def wrong_code():
    return [T_note("As first_contact up to the passkey sheet. The owner types the wrong digits (or cancels, or takes more than 30 seconds: the toy's stack reports all three the same way)."),
            {"do": "fail", "who": "ios", "error": "pairing failed", "note": "The read of Gate fails. The app must not loop: it waits for the owner"},
            T_drop("toy", "The toy drops the link and counts one failed try. Pairing mode stays open; the next try gets six new digits"),
            T_note("After the third failed try the toy closes pairing mode and will not open it again for five minutes.")]

transcripts = [
    {"name": "first_contact", "att_payload": 182, "covers": "Discover, read Info, the protected read that asks for the code, pair, hello, status, one hop", "steps": first_contact(182)},
    {"name": "first_contact_smallest_link", "att_payload": 20, "covers": "The same at ATT payload 20 (MTU 23): hello is %d frames up and %d down, the status answer %d" % (len(frames(0, raw_of("hello_req"), 20)), len(frames(0, raw_of("hello_res"), 20)), len(frames(0, raw_of("status_get_res"), 20))), "steps": first_contact(20)},
    {"name": "nap_and_return", "att_payload": 182, "covers": "The sleep hint, the drop, a real nap, reconnecting without a code, a fresh hello and status", "steps": nap_and_return()},
    {"name": "missed_sleep_hint", "att_payload": 182, "covers": "A drop with no hint must not be shown as a nap", "steps": missed_hint()},
    {"name": "toy_restarted", "att_payload": 182, "covers": "boot changed between sessions", "steps": restarted()},
    {"name": "lost_identify_reply", "att_payload": 182, "covers": "A request ends with its connection; an action is never repeated automatically", "steps": lost_identify_reply()},
    {"name": "same_id_retry", "att_payload": 182, "covers": "Asking again with the same id on the same connection gets the remembered answer", "steps": same_id_retry()},
    {"name": "unpaired_bystander", "att_payload": 182, "covers": "What a phone that never paired can and cannot do with an awake, bonded toy", "steps": bystander()},
    {"name": "stale_bond_toy_forgot", "att_payload": 182, "covers": "The iPhone holds a bond the toy has removed", "steps": stale_toy_forgot()},
    {"name": "stale_bond_phone_forgot", "att_payload": 182, "covers": "The toy holds a bond the iPhone has removed", "steps": stale_phone_forgot()},
    {"name": "incompatible_firmware", "att_payload": 182, "covers": "Stopping before pairing", "steps": incompatible()},
    {"name": "request_before_hello", "att_payload": 182, "covers": "hello must come first", "steps": pre_hello()},
    {"name": "wrong_code", "att_payload": 182, "covers": "A failed pairing try", "steps": wrong_code()},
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
mvec("id_with_a_fraction", "Ids are whole numbers", b'{"t":"req","id":2.5,"op":"status.get"}', {"discard": "envelope"})
mvec("id_too_big", "1 to 2147483647", b'{"t":"req","id":2147483648,"op":"status.get"}', {"discard": "envelope"})
mvec("id_at_the_top", "", b'{"t":"req","id":2147483647,"op":"status.get"}', {"message": {"t": "req", "id": 2147483647, "op": "status.get"}})
mvec("args_not_an_object", "", b'{"t":"req","id":2,"op":"status.get","a":[]}', {"discard": "envelope"})
mvec("answer_without_ok", "", b'{"t":"res","id":2,"r":{}}', {"discard": "envelope"})
mvec("failure_with_id_zero", "The only message that may carry id 0", raw_of("err_frame"), {"message": BY["err_frame"]["json"]})
mvec("success_with_id_zero", "", b'{"t":"res","id":0,"ok":true,"r":{}}', {"discard": "envelope"})
mvec("event_without_seq", "", b'{"t":"evt","ev":"sleep","d":{"why":"nap"}}', {"discard": "envelope"})

doc = {
    "about": "Fixtures for the M2 (first contact) profile of the PROPOSED Companion Link protocol. Generated by integration/tools/make_m2_fixtures.py; see integration/M2_PROFILE.md. The unit, names and codes are made up. Compare messages by value, frames by bytes.",
    "profile": {"revision": 2, "protocol": [1, 0], "status": "proposed for the app engineer's review"},
    "uuids": UUIDS,
    "limits": {"toy_accepts_message_bytes": TOY_ACCEPTS, "toy_sends_message_bytes_at_most": TOY_SENDS, "frame_bytes_at_most": FRAME_CAP, "frame_header_bytes": HEADER,
               "frame_gap_ms": GAP_MS, "request_id": [1, ID_MAX], "answer_deadline_ms": 5000, "identify_spacing_ms": 5000},
    "info": info,
    "gate": gate,
    "messages": M,
    "transcripts": transcripts,
    "framing_vectors": V,
    "message_vectors": MV,
    "discard_reasons": list(Receiver.WHY),
}

# every frame in every transcript goes back together into the message it names, within the limits
for t in transcripts:
    for st in t["steps"]:
        if "frames_hex" not in st:
            continue
        fl = [bytes.fromhex(h) for h in st["frames_hex"]]
        assert all(len(f) <= min(t["att_payload"], FRAME_CAP) for f in fl), (t["name"], st["message"])
        rx = Receiver(TOY_ACCEPTS if st["who"] == "app" else TOY_SENDS)
        out = [o for o in (rx.feed(f) for f in fl) if o]
        assert len(out) == 1 and "message" in out[0], (t["name"], st["message"], out)
        if st["message"] in BY:
            assert out[0]["message"] == BY[st["message"]]["json"]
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
