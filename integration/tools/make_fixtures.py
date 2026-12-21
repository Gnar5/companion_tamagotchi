#!/usr/bin/env python3
"""Builds integration/fixtures/ble_v1.json: sample messages, frames and signatures for the PROPOSED
Companion Link protocol (see ../BLE_PROTOCOL.md and ../RELAY_API.md).

Nothing here runs on a Companion. It exists so that the iOS side can build a simulated Companion, and so that
both sides can check their framing and signing against the same numbers before any hardware is involved.

Usage:  python3 integration/tools/make_fixtures.py          (rewrites the JSON and checks itself)
"""
import base64, hashlib, hmac, json, os, struct, sys

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "..", "fixtures", "ble_v1.json")

UUID_BASE = "876B{:04X}-2353-428A-87E6-5A76983E7BBB"
UUIDS = {"service": UUID_BASE.format(1), "info": UUID_BASE.format(2), "rx": UUID_BASE.format(3), "tx": UUID_BASE.format(4)}

FRAME_HEADER = 3          # msg_id, index, count
MAX_MESSAGE = 4096


def compact(obj):
    """Messages are compact UTF-8 JSON: no spaces, keys in the order given."""
    return json.dumps(obj, separators=(",", ":"), ensure_ascii=False).encode("utf-8")


def frames(msg_id, payload, att_payload):
    """Split one message into frames for a link whose ATT payload (MTU - 3) is att_payload bytes."""
    room = att_payload - FRAME_HEADER
    parts = [payload[i:i + room] for i in range(0, len(payload), room)] or [b""]
    assert len(parts) <= 255 and len(payload) <= MAX_MESSAGE
    return [bytes([msg_id & 255, i, len(parts)]) + p for i, p in enumerate(parts)]


def join(frame_list):
    """What the receiver does: check the headers, put the pieces back together."""
    mid, count = frame_list[0][0], frame_list[0][2]
    assert len(frame_list) == count
    for i, f in enumerate(frame_list):
        assert f[0] == mid and f[1] == i and f[2] == count
    return b"".join(f[FRAME_HEADER:] for f in frame_list)


def info_value(unit, fw, flags, major_max=1, major_min=1, minor=0, enc=1, max_msg=MAX_MESSAGE):
    """The Info characteristic: 16 bytes, readable before pairing."""
    return struct.pack("<BBBB3s3sBBHH", 1, major_max, major_min, minor, bytes.fromhex(unit), bytes(fw), flags, enc, max_msg, 0)


def b64u(b):
    return base64.urlsafe_b64encode(b).decode().rstrip("=")


def mac(key, label, text):
    return hmac.new(key.encode("ascii"), (label + "\n" + text).encode("utf-8"), hashlib.sha256).hexdigest()


def seal_request(key, body):
    """Relay v2 (proposed): the unit's form-encoded fields without its key, then a signature made with the key."""
    return body + "&mac=" + mac(key, "companion-relay-v2", body)


def seal_reply(key, seq, lines):
    """Relay v2 (proposed): the answer's lines, then a signature that also covers the request's seq."""
    return lines + "mac " + mac(key, "companion-relay-v2-reply", str(seq) + "\n" + lines) + "\n"


# ---------- made-up units (not real ones) ----------
UNIT, KEY = "0A1B2C", "00112233445566aa"
FRIEND = "0D4E5F"
APP_ID = b64u(bytes(range(0x10, 0x20)))

F_SETUP, F_PAIRING, F_BONDED, F_WIFI, F_BUSY = 1, 2, 4, 8, 16

info = {
    "layout": "u8 format=1, u8 proto_major_max, u8 proto_major_min, u8 proto_minor, u8[3] unit, u8[3] fw, u8 flags, u8 encodings, u16le max_message, u16le reserved",
    "flags": {"1": "set up", "2": "pairing mode open", "4": "has a bonded phone", "8": "a WiFi network is saved", "16": "busy (installing an update)"},
    "examples": [
        {"name": "new_in_pairing_mode", "note": "Just set up, pairing mode opened from the toy's menu, no phone bonded, no WiFi", "hex": info_value(UNIT, (0, 13, 0), F_SETUP | F_PAIRING).hex()},
        {"name": "bonded_not_pairing", "note": "Everyday: the unit ID reads as zeros until the link is encrypted", "hex": info_value("000000", (0, 13, 0), F_SETUP | F_BONDED | F_WIFI).hex()},
        {"name": "future_major_2_and_1", "note": "A later firmware that speaks majors 1 and 2", "hex": info_value("000000", (0, 20, 3), F_SETUP | F_BONDED | F_WIFI, major_max=2, major_min=1).hex()},
        {"name": "future_major_2_only", "note": "A firmware an old app cannot talk to: the app must say 'update the app' and not connect further", "hex": info_value("000000", (1, 2, 0), F_SETUP | F_BONDED | F_WIFI, major_max=2, major_min=2).hex()},
        {"name": "installing_update", "note": "Busy: expect the link to drop and the unit to restart", "hex": info_value("000000", (0, 13, 0), F_SETUP | F_BONDED | F_WIFI | F_BUSY).hex()},
    ],
}

STATUS = {
    "unit": UNIT, "fw": "0.13.0", "setup": True, "owner": "Sam",
    "pet": {"kind": "kitten", "pal": 0, "name": "Biscuit", "level": 5, "xp": 212.5, "day": 12, "mood": "happy", "asleep": False},
    "needs": {"food": 82, "fun": 64, "love": 90},
    "bat": {"pct": 80, "chg": False},
    "net": {"wifi_saved": 1, "wifi_ok_s": 340, "relay_ok_s": 65, "time_ok": True, "utc_off": -25200},
    "ota": {"state": "none"},
    "talk": True, "sound": False,
}

sync_body = ("unit=%s&seq=304942678023&name=Sam&pet=3&pal=0&pn=Biscuit&v=0.13.0&bt=80&ch=0&lv=5&up=42&rs=power%%20on&out=%s:0&ack=118" % (UNIT, FRIEND))
sync_reply_lines = "ok 304942678023\nf %s 2 1 Juniper\nn %s Pickle\nm 119 %s 1 40\nnow 1798000000\n" % (FRIEND, FRIEND, FRIEND)
sealed_req = seal_request(KEY, sync_body)
sealed_rep = seal_reply(KEY, 304942678023, sync_reply_lines)

grant_fields = {"unit": UNIT, "app_id": APP_ID, "exp": 1805776000, "scope": "manage", "epoch": 3}
grant_text = "\n".join(str(grant_fields[k]) for k in ("unit", "app_id", "exp", "scope", "epoch"))
grant_mac = mac(KEY, "companion-grant-v1", grant_text)

M = []   # (name, from, note, message)
def msg(name, who, note, obj): M.append({"name": name, "from": who, "note": note, "json": obj})

msg("hello_req", "app", "First message on every encrypted connection", {"t": "req", "id": 1, "op": "hello", "a": {"proto": [1, 1], "app": "1.0.0", "os": "iOS 26.2", "app_id": APP_ID}})
msg("hello_res", "toy", "", {"t": "res", "id": 1, "ok": True, "r": {"proto": 1, "minor": 0, "fw": "0.13.0", "unit": UNIT, "caps": ["status", "identify", "setup", "wifi", "time", "wx", "ota", "grant", "bond", "diag", "relay"], "max_msg": 4096, "role": "owner", "boot": 71, "now": 1798000000, "time_ok": True}})
msg("hello_res_unsupported", "toy", "The app offered majors 1 to 1; this firmware speaks only 2", {"t": "res", "id": 1, "ok": False, "err": {"code": "unsupported_version", "msg": "this toy needs a newer app", "min": 2, "max": 2}})
msg("status_get_req", "app", "", {"t": "req", "id": 2, "op": "status.get"})
msg("status_get_res", "toy", "About 400 bytes: three frames on a default iPhone link, 24 at the smallest MTU", {"t": "res", "id": 2, "ok": True, "r": STATUS})
msg("status_get_res_not_set_up", "toy", "A toy fresh from its box: no owner, no name, the creature picked before wrapping", {"t": "res", "id": 2, "ok": True, "r": {"unit": UNIT, "fw": "0.13.0", "setup": False, "owner": "", "pet": {"kind": "kitten", "pal": 0, "name": "", "level": 1, "xp": 0, "day": 0, "mood": "happy", "asleep": False}, "needs": {"food": 100, "fun": 100, "love": 100}, "bat": {"pct": 100, "chg": True}, "net": {"wifi_saved": 0, "wifi_ok_s": -1, "relay_ok_s": -1, "time_ok": False, "utc_off": 0}, "ota": {"state": "none"}, "talk": True, "sound": False}})
msg("identify_req", "app", "The creature hops and a phone mark shows for three seconds, so the owner knows which toy this is", {"t": "req", "id": 3, "op": "identify"})
msg("identify_res", "toy", "", {"t": "res", "id": 3, "ok": True, "r": {}})
msg("wifi_scan_req", "app", "", {"t": "req", "id": 4, "op": "wifi.scan"})
msg("wifi_scan_res", "toy", "2.4 GHz networks only: a 5 GHz-only network never appears", {"t": "res", "id": 4, "ok": True, "r": {"nets": [{"ssid": "Maple House", "rssi": -48, "sec": True, "saved": False}, {"ssid": "Maple House Guest", "rssi": -51, "sec": False, "saved": False}, {"ssid": "Caf\u00e9 Luna", "rssi": -77, "sec": True, "saved": False}]}})
msg("wifi_join_req", "app", "The password is write-only: no message ever returns it", {"t": "req", "id": 5, "op": "wifi.join", "a": {"ssid": "Maple House", "psk": "correct horse battery staple"}})
msg("wifi_join_res", "toy", "Sent only after the toy has joined and reached the internet (up to 30 s)", {"t": "res", "id": 5, "ok": True, "r": {"state": "joined", "saved": 1}})
msg("wifi_join_res_wrong_password", "toy", "", {"t": "res", "id": 5, "ok": False, "err": {"code": "wifi_failed", "why": "auth", "msg": "wrong password"}})
msg("wifi_join_res_not_found", "toy", "", {"t": "res", "id": 5, "ok": False, "err": {"code": "wifi_failed", "why": "not_found", "msg": "network not in range (2.4 GHz only)"}})
msg("setup_set_req", "app", "Only the keys present are changed", {"t": "req", "id": 6, "op": "setup.set", "a": {"owner": "Sam", "pet_name": "Biscuit", "talk": True}})
msg("setup_set_res", "toy", "Echoes what is now stored (the toy cleans names: plain letters, 16 and 12 at most)", {"t": "res", "id": 6, "ok": True, "r": {"owner": "Sam", "pet_name": "Biscuit", "city": "", "scene_sel": 0, "talk": True}})
msg("setup_get_req", "app", "", {"t": "req", "id": 15, "op": "setup.get"})
msg("setup_get_res", "toy", "The birthday is not here on purpose: it stays on the toy", {"t": "res", "id": 15, "ok": True, "r": {"owner": "Sam", "pet_name": "Biscuit", "city": "", "scene_sel": 0, "talk": True}})
msg("wifi_list_req", "app", "", {"t": "req", "id": 16, "op": "wifi.list"})
msg("wifi_list_res", "toy", "Names only", {"t": "res", "id": 16, "ok": True, "r": {"nets": [{"ssid": "Maple House", "last_ok_s": 340}], "max": 3}})
msg("wifi_forget_req", "app", "", {"t": "req", "id": 17, "op": "wifi.forget", "a": {"ssid": "Maple House"}})
msg("wifi_forget_res", "toy", "Forgetting a network that is not saved is also ok", {"t": "res", "id": 17, "ok": True, "r": {"saved": 0}})
msg("bond_list_req", "app", "", {"t": "req", "id": 18, "op": "bond.list"})
msg("bond_list_res", "toy", "", {"t": "res", "id": 18, "ok": True, "r": {"bonds": [{"slot": 1, "role": "owner", "app_id": APP_ID, "this": True}], "max": 2}})
msg("bond_forget_req", "app", "Removing this phone's own bond ends the session: the toy answers, then drops the link", {"t": "req", "id": 19, "op": "bond.forget", "a": {"slot": 1}})
msg("bond_forget_res", "toy", "", {"t": "res", "id": 19, "ok": True, "r": {"bonds": 0}})
msg("time_set_req", "app", "Seconds since 1970 UTC and the phone's offset from UTC in seconds", {"t": "req", "id": 7, "op": "time.set", "a": {"utc": 1798000000, "off": -25200}})
msg("time_set_res", "toy", "", {"t": "res", "id": 7, "ok": True, "r": {"was_off_s": 3}})
msg("wx_set_req", "app", "What the toy itself reads from the weather service today, fetched by the phone instead", {"t": "req", "id": 8, "op": "wx.set", "a": {"at": 1798000000, "temp_f": 71.2, "code": 3, "wind_mph": 4.0, "gust_mph": 9.0, "utc_off": -25200, "lat": 33.4, "lon": -112.1, "region": "Arizona"}})
msg("wx_set_res", "toy", "", {"t": "res", "id": 8, "ok": True, "r": {"weather": "cloudy", "scene": "desert"}})
msg("net_evt_online", "app", "The app says whether the phone can reach the internet right now", {"t": "evt", "seq": 1, "ev": "net", "d": {"online": True}})
msg("relay_carry_req", "toy", "The toy asks the phone to carry one sealed request to the relay. The phone cannot read meaning into it or change it", {"t": "req", "id": 1, "op": "relay.carry", "a": {"path": "/v2/sync", "env": sealed_req}})
msg("relay_carry_res", "app", "The relay's sealed answer, untouched", {"t": "res", "id": 1, "ok": True, "r": {"status": 200, "env": sealed_rep}})
msg("relay_carry_res_offline", "app", "The phone has no internet, or the relay did not answer", {"t": "res", "id": 1, "ok": False, "err": {"code": "offline", "msg": "no route to the relay", "retry_ms": 60000}})
msg("relay_carry_res_refused", "app", "The relay answered with an error. Its text is passed back as it came", {"t": "res", "id": 1, "ok": True, "r": {"status": 403, "env": "err stale seq\n"}})
msg("owner_grant_req", "app", "Asks the toy to vouch for this app to the relay. The toy shows 'Let this phone manage me?' and waits for a tap", {"t": "req", "id": 9, "op": "owner.grant", "a": {"app_id": APP_ID, "scope": "manage", "days": 90}})
msg("owner_grant_res", "toy", "", {"t": "res", "id": 9, "ok": True, "r": dict(grant_fields, mac=grant_mac)})
msg("owner_grant_res_declined", "toy", "Nobody tapped Yes within 30 s, or somebody tapped No", {"t": "res", "id": 9, "ok": False, "err": {"code": "declined", "msg": "not confirmed on the toy"}})
msg("ota_check_req", "app", "", {"t": "req", "id": 10, "op": "ota.check"})
msg("ota_check_res", "toy", "The toy checks and installs over its own WiFi, as today", {"t": "res", "id": 10, "ok": True, "r": {"state": "waiting", "offer": "0.13.1", "notes": "I learned a new trick!"}})
msg("ota_check_res_no_wifi", "toy", "", {"t": "res", "id": 10, "ok": False, "err": {"code": "offline", "msg": "no WiFi network in reach"}})
msg("diag_get_req", "app", "", {"t": "req", "id": 11, "op": "diag.get"})
msg("diag_get_res", "toy", "", {"t": "res", "id": 11, "ok": True, "r": {"reset": "power on", "up_min": 42, "heap": 181240, "heap_low": 96400, "nvs_free": 212, "frame_ms": 32, "bonds": 1}})
msg("evt_state", "toy", "A hint that something on status.get changed. Only the changed parts are sent", {"t": "evt", "seq": 4, "ev": "state", "d": {"bat": {"pct": 70, "chg": False}}})
msg("evt_sleep", "toy", "The toy is about to nap; the link drops right after. It comes back when the toy next wakes", {"t": "evt", "seq": 5, "ev": "sleep", "d": {"why": "nap"}})
msg("err_unknown_op", "toy", "An op this firmware does not have", {"t": "res", "id": 12, "ok": False, "err": {"code": "unknown_op", "msg": "scrapbook.read"}})
msg("err_busy", "toy", "Try again after retry_ms", {"t": "res", "id": 13, "ok": False, "err": {"code": "busy", "msg": "joining WiFi", "retry_ms": 3000}})
msg("err_not_authorized", "toy", "A guest role asked for something only an owner may do", {"t": "res", "id": 14, "ok": False, "err": {"code": "not_authorized", "msg": "owner only"}})
msg("err_bad_request", "toy", "The frames arrived but were not valid JSON, or a needed field was missing", {"t": "res", "id": 0, "ok": False, "err": {"code": "bad_request", "msg": "not JSON"}})

for m in M:
    raw = compact(m["json"])
    m["bytes"] = len(raw)
    m["utf8_hex"] = raw.hex()

status_raw = compact(next(m for m in M if m["name"] == "status_get_res")["json"])
hello_raw = compact(next(m for m in M if m["name"] == "hello_req")["json"])
framing = {
    "header": "byte 0 msg_id (rolls 0..255, per direction), byte 1 index (from 0), byte 2 count (1..255); then the piece of the message",
    "examples": [
        {"name": "hello_req_one_frame", "note": "ATT payload 182 (an iPhone's usual MTU of 185): the whole message fits", "att_payload": 182, "msg_id": 0, "frames_hex": [f.hex() for f in frames(0, hello_raw, 182)]},
        {"name": "status_res_three_frames", "note": "ATT payload 182", "att_payload": 182, "msg_id": 7, "frames_hex": [f.hex() for f in frames(7, status_raw, 182)]},
        {"name": "hello_req_smallest_mtu", "note": "ATT payload 20 (MTU 23, the least any link has): 17 bytes of message a frame", "att_payload": 20, "msg_id": 0, "frames_hex": [f.hex() for f in frames(0, hello_raw, 20)]},
    ],
}

scenarios = [
    {"name": "first_pairing", "steps": [
        "Owner opens Menu > cog > Phone on the toy. The toy shows six digits and advertises with the pairing flag (Info: new_in_pairing_mode)",
        "App scans for the service UUID, connects, reads Info, checks proto majors overlap",
        "App subscribes to TX. The toy asks for encryption; iOS shows its passkey sheet; the owner types the six digits",
        "Bonded. App sends hello_req; toy answers hello_res with role owner",
        "App sends status_get_req, then identify_req"]},
    {"name": "wrong_passkey", "steps": [
        "As first_pairing, but the digits are wrong: pairing fails, iOS reports an authentication error, the toy drops the link",
        "The toy shows new digits. After three failures pairing mode closes for five minutes"]},
    {"name": "everyday_reconnect", "steps": [
        "The app has called connect() on the known peripheral and left it pending (it never times out)",
        "The toy wakes (picked up) and advertises for the bonded phone. iOS connects, possibly waking the app in the background",
        "Link encrypts from the stored bond, with no dialog. App sends hello_req (always, every connection)",
        "App sends net_evt_online. The toy sends relay_carry_req; the app posts it and answers relay_carry_res",
        "Ten quiet minutes later the toy sends evt_sleep and drops the link. The app calls connect() again"]},
    {"name": "link_lost_mid_message", "steps": [
        "The toy has sent frames 0 and 1 of 3 when the link drops",
        "The app throws away the partial message. Nothing is applied",
        "On reconnect: hello again, ids start again from 1, and the app repeats status_get_req"]},
    {"name": "carry_while_phone_offline", "steps": [
        "App sent net evt with online false, or sent nothing",
        "If the toy still asks: relay_carry_res_offline. The toy keeps its outgoing messages (they are saved on the toy) and may try its own WiFi",
        "When the phone is back online the app sends net_evt_online and the toy asks again with the SAME seq and body"]},
    {"name": "carry_answer_lost", "steps": [
        "The app posted the sealed request and the relay acted on it, but the link dropped before relay_carry_res reached the toy",
        "On reconnect the toy sends the same sealed request again (same seq). The relay recognises the seq and returns the same sealed answer without acting twice",
        "A stale seq that is not the latest gets relay_carry_res_refused"]},
    {"name": "incompatible_firmware", "steps": [
        "App reads Info future_major_2_only before pairing: no overlap with the majors it speaks",
        "The app does not start pairing. It tells the owner to update the app",
        "If Info looked fine but hello is refused: hello_res_unsupported, then the app disconnects"]},
    {"name": "toy_was_reset", "steps": [
        "The toy was reset for a new owner: it forgot every bond. The iPhone still holds its half",
        "Connecting fails to encrypt (iOS: 'Peer removed pairing information')",
        "The app must have iOS forget the accessory (AccessorySetupKit removal, or Settings > Bluetooth > Forget) before pairing again"]},
    {"name": "wifi_setup", "steps": [
        "wifi_scan_req -> wifi_scan_res. The owner picks a network and types its password in the app",
        "wifi_join_req. The toy may answer err_busy to other requests meanwhile. BLE may stall for a few seconds while WiFi joins: one radio",
        "wifi_join_res, or wifi_join_res_wrong_password / wifi_join_res_not_found. On failure nothing is saved"]},
]

doc = {
    "about": "Fixtures for the PROPOSED Companion Link protocol, version 1.0. Generated by integration/tools/make_fixtures.py. Unit IDs, keys and names are made up.",
    "uuids": UUIDS,
    "info": info,
    "framing": framing,
    "messages": M,
    "relay_v2": {
        "note": "PROPOSED. Not deployed. The key is the unit's existing relay key, used as its ASCII text.",
        "unit": UNIT, "key": KEY,
        "request_body": sync_body,
        "request_mac_input": "companion-relay-v2\n" + sync_body,
        "request_sealed": sealed_req,
        "reply_lines": sync_reply_lines,
        "reply_mac_input": "companion-relay-v2-reply\n304942678023\n" + sync_reply_lines,
        "reply_sealed": sealed_rep,
        "bad": [
            {"name": "tampered_body", "sealed": sealed_req.replace("lv=5", "lv=9"), "expect": "403 err bad mac"},
            {"name": "replayed_older_seq", "sealed": seal_request(KEY, sync_body.replace("304942678023", "304942678020")), "expect": "403 err stale seq"},
            {"name": "wrong_key", "sealed": seal_request("ffffffffffffffff", sync_body), "expect": "403 err bad mac"},
        ],
    },
    "grant_v1": {"note": "PROPOSED. What owner.grant returns and POST /v2/app/enroll would check.", "key": KEY, "fields": grant_fields,
                 "mac_input": "companion-grant-v1\n" + grant_text, "mac": grant_mac},
    "scenarios": scenarios,
}

# ---------- check itself ----------
for ex in framing["examples"]:
    fl = [bytes.fromhex(h) for h in ex["frames_hex"]]
    assert all(len(f) <= ex["att_payload"] for f in fl)
    json.loads(join(fl).decode("utf-8"))
for m in M:
    assert json.loads(bytes.fromhex(m["utf8_hex"]).decode("utf-8")) == m["json"] and m["bytes"] <= MAX_MESSAGE
for ex in info["examples"]:
    assert len(bytes.fromhex(ex["hex"])) == 16
body, _, got = sealed_req.rpartition("&mac=")
assert hmac.compare_digest(got, mac(KEY, "companion-relay-v2", body))
lines, _, tail = sealed_rep.rstrip("\n").rpartition("\nmac ")
assert hmac.compare_digest(tail, mac(KEY, "companion-relay-v2-reply", "304942678023\n" + lines + "\n"))
for bad in doc["relay_v2"]["bad"][:1] + doc["relay_v2"]["bad"][2:]:
    b, _, g = bad["sealed"].rpartition("&mac=")
    assert not hmac.compare_digest(g, mac(KEY, "companion-relay-v2", b))

with open(OUT, "w", encoding="utf-8") as f:
    json.dump(doc, f, indent=1, ensure_ascii=False)
    f.write("\n")
biggest = max(M, key=lambda m: m["bytes"])
print("wrote %s: %d messages (largest %s, %d bytes), %d scenarios; all checks passed" % (os.path.relpath(OUT), len(M), biggest["name"], biggest["bytes"], len(scenarios)))
if "--show" in sys.argv:
    print(json.dumps({"uuids": UUIDS, "info": [(e["name"], e["hex"]) for e in info["examples"]], "sealed_req": sealed_req, "sealed_rep": sealed_rep,
                      "grant_mac": grant_mac, "app_id": APP_ID, "frames": framing["examples"][0]["frames_hex"], "status_frames": [len(h) // 2 for h in framing["examples"][1]["frames_hex"]],
                      "small": len(framing["examples"][2]["frames_hex"]), "status_bytes": len(status_raw), "hello_bytes": len(hello_raw)}, indent=1))
