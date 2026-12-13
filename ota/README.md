# Releasing an over-the-air update

Every push is built by the Firmware workflow, which proves it compiles. Nothing reaches a unit until `release.json` in this folder says so.

To release the version that is in `firmware/companion_world_v0.5_ws146/`:

1. Set `"version"` in `release.json` to the sketch's `FW_VERSION` (for example `"0.6.1"`).
2. Set `"units"` to the unit IDs that should get it, separated by commas (for example `"C3B2A1,0A1B2C"`). Leave it empty for every unit.
3. Set `"notes"` to one short line (40 characters at most) that the toy shows after it updates. A line too long for the round screen is shown on two; anything past 47 characters is cut off.
4. Commit. The workflow publishes the built file and a manifest to the `ota` branch, and units pick it up within a day.

To widen a release from a few units to everyone, empty `"units"` and commit again. A version's file never changes once published; to ship different code, raise `FW_VERSION`.

A unit only installs a version newer than its own, while it is asleep or has been left alone for a few minutes, and with enough battery. If a new version fails to start, the unit goes back to the old one and skips that version.
