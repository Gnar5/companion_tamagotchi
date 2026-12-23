# Draft for Espressif: refuse a pairing whose method does not meet the security level

**Status: SHELVED. Not posted, and not to be posted.** On Dec 23, 2026 the owner first chose to ask Espressif,
then decided the same day to keep this internal and fix it with our own patch (`bench/h4/README.md`). The
draft is kept only in case that changes; posting would be the owner's own act. Nothing below names the
project, a person, an address or a key.

---

**Title:** NimBLE: `sm_sec_lvl` 3/4 still completes Just Works when the peer sets MITM but has no usable IO (upstream fix `77615f0` is not in esp-nimble)

**Environment**

- ESP32-S3, arduino-esp32 4.0.0 (ESP-IDF v6.1.1 `051e4c4`, esp-nimble `544bb66`).
- Also read: esp-nimble `nimble-1.10.0-idf` at `f09486f` (Dec 15, 2026). Same code path.

**What happens**

- Peripheral: IO capability DisplayOnly; bonding, MITM and Secure Connections requested.
- Central (BlueZ 5.82) sends a Pairing Request with AuthReq `0x2D` (bonding, MITM, SC, CT2) and IO capability DisplayYesNo.
- Pairing completes as LE Secure Connections **Just Works**. The peripheral reports `encrypted=1 authenticated=0 bonded=1`; the central keeps a bond.
- The application hears nothing until `BLE_GAP_EVENT_ENC_CHANGE` with status 0, because Just Works raises no passkey action. It cannot refuse before the bond exists.
- Observed on hardware with the default `sm_sec_lvl`. With `ble_hs_cfg.sm_sec_lvl = 4` and `sm_sc_only = 1` the source gives the same outcome (see below); that combination has been checked against the vendor functions in a native test, not yet re-run on hardware.

**Why**

- `ble_sm_verify_auth_requirements()` checks the MITM and SC bits of the peer's request.
- `ble_sm_sc_io_action()` then selects the method from the two IO capabilities; DisplayOnly with DisplayOnly, DisplayYesNo or NoInputNoOutput gives no action, which is Just Works.
- Nothing compares the selected method with the configured level.

**Expected**

- Pairing Failed with "Authentication Requirements" in answer to the Pairing Request, before any key exchange, when the level is 3 or 4 and the selected method is not authenticated. The Core Specification asks for this when the key generation method cannot give the required security (Vol 3, Part H, 2.3.5.1).
- Apache NimBLE does this since `77615f0` (Oct 7, 2026, "nimble/host: Enforce configured SM level on selected pairing method"): `ble_sm_verify_sec_lvl()` in `nimble/host/src/ble_sm.c`.

**Request**

- Port that check to esp-nimble using the run-time `ble_hs_cfg.sm_sec_lvl` (and `sm_sc_only`), in both the request and the response handler.
- Say which ESP-IDF release would carry it.

**Workaround today**

- Check `sec_state.authenticated` after `ENC_CHANGE`, delete the bond and disconnect. The peer still keeps its half, so this is cleanup, not refusal.
