# Integration: the Companion and its iOS app

The shared contract between this repository (the toy: firmware, relay, updates) and `companion_ios` (the
app). First written Dec 21, 2026, against firmware v0.11.18.

**Nothing about Bluetooth or app access is built yet** (a development-board experiment, `bench/ble_bench`, exists and has been compiled). These documents describe what exists, and propose
what does not. Each one says which is which.

**For the app engineer, Dec 21:** [REVIEW_RESPONSE.md](REVIEW_RESPONSE.md) answers the M0 review and says what to look at.

Read in this order:

| # | Document | What it is |
|---|---|---|
| 1 | [PROJECT_OVERVIEW.md](PROJECT_OVERVIEW.md) | The product, the hardware and its limits, how the firmware works and ships, the design language |
| 2 | [DEVELOPMENT_HANDOFF.md](DEVELOPMENT_HANDOFF.md) | Who owns what, milestones, blockers, how the contract changes, open decisions, the first test |
| 3 | [M2_PROFILE.md](M2_PROFILE.md) | **Agreed for development, revision 3 (Dec 21). Production Bluetooth waits for the hardware evidence.** The narrow subset built first: pair, `hello`, status, nap, return (and `identify`, the hop, as a development diagnostic only) |
| 3b | [BLE_PROTOCOL.md](BLE_PROTOCOL.md) | **Proposed.** The wider Bluetooth LE protocol, version 1.0 |
| 4 | [CONNECTIVITY_ARCHITECTURE.md](CONNECTIVITY_ARCHITECTURE.md) | **Proposed.** Phone link, WiFi and offline; what iOS and the ESP32-S3 allow; how the trade-offs get measured |
| 5 | [RELAY_API.md](RELAY_API.md) | The relay as it stands, and **proposed** additions for a phone acting as a gateway |
| 6 | [DATA_MODEL.md](DATA_MODEL.md) | Every piece of data, where it lives, and who is authoritative |
| 7 | [TEST_FIXTURES.md](TEST_FIXTURES.md) | Sample messages, frames, signatures and scenarios for a simulated Companion |

Machine-readable:

- [fixtures/relay_sync_v1.json](fixtures/relay_sync_v1.json): real requests and answers, captured from the relay's code.
- [M2_REVIEW_RESPONSE.md](M2_REVIEW_RESPONSE.md): the reply to the review of M2 revision 2, with the hash to pin.
- [ESPRESSIF_ISSUE_DRAFT.md](ESPRESSIF_ISSUE_DRAFT.md): a draft request to Espressif to adopt the upstream H4 fix. Not posted; the owner's to send.
- [H4_DEV1_REVIEW.md](H4_DEV1_REVIEW.md): the review of the app engineer's H4-dev1 candidate (a guard that refuses a pairing without the code before any bond). Development probe only.
- [fixtures/ble_m2.json](fixtures/ble_m2.json): the M2 profile as byte-exact transcripts and vectors. [tools/make_m2_fixtures.py](tools/make_m2_fixtures.py) builds and checks it.
- [fixtures/ble_v1.json](fixtures/ble_v1.json): the proposed protocol's messages, frames and signatures.
- [tools/make_fixtures.py](tools/make_fixtures.py): builds and checks the second file. Python 3, no packages.

Art:

- [assets/](assets/README.md): the toy's art as 701 PNG files for the app (creatures, hats, gifts, scenes,
  homes, rooms, interface), with sizes, colors and anchor points in `assets/manifest.json`. Made from the
  firmware's own drawing code by `test/assets.sh`; start with the overview sheets in `assets/_sheets/`.

Three things to hold on to:

1. **The toy works alone.** No phone, no internet and no account are ever required.
2. **The toy is the only home of the creature.** A phone carries and displays. It never holds progress.
3. **A link is a visit, not a tether.** The toy sleeps most of the day and no radio is on while it does.
