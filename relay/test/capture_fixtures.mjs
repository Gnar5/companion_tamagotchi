// Runs the real relay (src/index.js) locally and records real requests and answers into
// integration/fixtures/relay_sync_v1.json, for integration/TEST_FIXTURES.md.
//   Usage, from the relay folder:  node test/capture_fixtures.mjs
// Run it again whenever the relay's answers change, and commit the file it writes. (The third number of a "w"
// line is the message's age in seconds, so a run that crosses a second shows 1 where another shows 0.)
import { Miniflare, convertV4MiniflareOptions } from "miniflare";
import { writeFileSync } from "node:fs";
import { fileURLToPath } from "node:url";
const mf = new Miniflare(convertV4MiniflareOptions({
  cf: false, scriptPath: "src/index.js", modules: true, compatibilityDate: "2026-12-01",
  d1Databases: ["DB"], bindings: { GROUP: "0A1B2C,0D4E5F,0F6A7B", TALK_UNITS: "0A1B2C", FAKE_MODEL: "1" },
}));
const out = [];
async function call(name, note, body, method = "POST", path = "/sync") {
  const r = await mf.dispatchFetch("http://relay.test" + path, method === "POST" ? { method, headers: { "content-type": "application/x-www-form-urlencoded" }, body } : { method });
  const text = await r.text();
  out.push({ name, note, request: { method, path, body: method === "POST" ? body : undefined }, response: { status: r.status, body: text } });
}
const A = "unit=0A1B2C&key=00112233445566aa&name=Sam&pet=3&pal=0&pn=Biscuit";
const B = "unit=0D4E5F&key=8899aabbccddeeff&name=Juniper&pet=2&pal=1&pn=Pickle";
const rep = "&v=0.11.18&bt=80&ch=0&lv=5&up=42&rs=power%20on";
await call("health", "GET / answers a fixed line", "", "GET", "/");
await call("first_call_enrolls", "A unit's first call: its key is remembered. Nobody else in the group has called yet, so no friends are listed", A + rep);
await call("second_unit_sees_first", "Another unit joins: it is told about the first (f line, then n line with the creature's name)", B + rep);
await call("send_two", "Sam's unit sends a wave (0) and a heart (1) to Juniper's unit. The answer does not say they were taken: 'ok' is the acknowledgment", A + rep + "&out=0D4E5F:0,0D4E5F:1");
await call("receive_two", "Juniper's unit calls: both are waiting (w lines: from, kind, age in seconds). They are deleted as this answer is written", B + rep);
await call("receive_again_empty", "Calling again: nothing waiting. If the previous answer was lost on the way, those two messages are gone", B + rep);
await call("voice_lines", "Sam's unit asks for 2 lines to say on its own and 1 for taps, and a tune to hum (the local test model stands in for Claude)", A + rep + "&wi=2&wp=1&wh=1&ctx=" + encodeURIComponent("pet:kitten;pep:Steady;fav:rain;mood:happy;wx:clear;hour:14;scene:desert;lv:5;doing:hanging out;season:winter;day:12;ev:had a snack~played fetch"));
await call("talk_off", "A unit whose owner unticked 'Let it talk' sends tk=0 and asks for nothing", B + rep + "&tk=0");
await call("old_firmware", "Firmware older than v0.11 sends only the first five fields", "unit=0F6A7B&key=0123456789abcdef&name=Avery&pet=0&pal=2");
await call("out_to_stranger_dropped", "A message to a unit that is not in the group is dropped without an error", A + rep + "&out=FFFFFF:0");
await call("wrong_key", "Right unit ID, different key", "unit=0A1B2C&key=ffffffffffffffff&name=Sam&pet=3&pal=0");
await call("not_in_group", "A unit ID that is not in the group", "unit=ABCDEF&key=00112233445566aa&name=X&pet=0&pal=0");
await call("bad_unit", "A unit ID that is not six hex digits", "unit=XYZ&key=00112233445566aa");
await call("bad_key", "A key that is not 16 to 64 hex digits", "unit=0A1B2C&key=short");
await call("too_long", "A body over 2,000 characters", A + "&ctx=" + "x".repeat(2100));
await call("not_found", "Any other path", "", "GET", "/v2/sync");
await call("use_post", "GET on /sync", "", "GET", "/sync");
// More waiting than one answer carries: six go out, oldest first, and the rest stay for the next call
await call("send_five", "Sam's unit sends five to Juniper's (five is the most one call may send)", A + rep + "&out=0D4E5F:0,0D4E5F:1,0D4E5F:2,0D4E5F:3,0D4E5F:4");
await call("send_two_more", "and two more: seven are now waiting for Juniper's unit", A + rep + "&out=0D4E5F:5,0D4E5F:0");
await call("seven_waiting_first_six", "Juniper's unit calls: the six oldest, in the order sent. The seventh stays waiting (the firmware reads six from one answer)", B + rep);
await call("seven_waiting_the_seventh", "Its next call: the seventh", B + rep);
await call("seven_waiting_then_none", "and the call after: nothing waiting", B + rep);
writeFileSync(fileURLToPath(new URL("../../integration/fixtures/relay_sync_v1.json", import.meta.url)), JSON.stringify(out, null, 2) + "\n");
for (const o of out) console.log(`--- ${o.name} [${o.response.status}]\n${o.request.body ?? ""}\n=> ${JSON.stringify(o.response.body)}`);
await mf.dispose();
