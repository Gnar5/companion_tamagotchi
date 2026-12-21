# Connectivity architecture (PROPOSED)

How a Companion reaches the outside world once a phone can help, without ever needing one.

**Status:** today a unit has exactly one path: its own WiFi. Everything about Bluetooth below is proposed and
unmeasured. Section 9 is the plan for measuring it. Where a number appears without "measured", it is an
estimate.

## 1. Principles

1. **The toy decides.** It chooses a path for each job. The phone offers; it never commands the toy online.
2. **No path is required.** With no WiFi and no phone the toy is a complete toy: the creature, its needs,
   play, levels, the diary, its own lines. Only friends, the AI voice, real weather and updates wait.
3. **No path is assumed to be cheaper.** Bluetooth is added for reach and for setup. Whether it saves any
   battery is a question for the bench (section 8 explains why the answer is probably "not much").
4. **Losing a path mid-job is normal.** Every exchange can be repeated without harm.
5. **Nothing is stored on the phone that the toy needs back.** The phone carries. It is not a second home
   for the creature.

## 2. The three modes

| Mode | When | What works |
|---|---|---|
| **Offline** | No saved WiFi in reach, no phone connected | The whole toy. The clock runs on from the last time it was set. Messages to send wait on the toy. Weather stays as last known, then falls back to clear |
| **WiFi** | A saved network is in reach | Everything, as today |
| **Phone link** | A paired iPhone is connected over Bluetooth and says it is online | Clock, weather, rough place, relay exchanges. **Not updates** (section 6) |

Both WiFi and a phone can be available at once. They are not layered: each job picks one.

### Which path a job takes

| Job | First choice | Otherwise | Never |
|---|---|---|---|
| Relay exchange (friends, voice, report) | Phone link if up and online | WiFi visit | |
| Clock | Whichever path is up; a phone's time is accepted at once | NTP on a WiFi visit | |
| Weather and place | Phone link if up | WiFi visit | |
| Update check and download | WiFi | | Phone link (1.0) |
| WiFi setup | Phone link | The toy's own setup network and page, as today | |

Why the phone goes first when it is there: the link is already up, so the exchange costs a second of a
low-power radio instead of a 2 to 4 second WiFi join. **That reasoning is an assumption until measured.** If
the bench says otherwise, the order flips with one constant.

### Transitions

The toy holds no "mode" variable that can get stuck. Before each job it asks two questions: is a phone
connected and online, and when did WiFi last work.

| Event | The toy does |
|---|---|
| Wakes from a nap | Advertises for its phone (if it has one). Carries on with whatever is due |
| Phone connects and says `net: online` | Runs anything overdue through it at once: relay first, then clock, then weather |
| Phone disconnects, or says offline | Falls back to its WiFi schedule from where that left off. No restart of any back-off |
| A phone-carried exchange times out | Counts it as a failed look. Tries WiFi if a visit is due. Repeats the same sealed request next time |
| WiFi visit fails | Today's back-off: 1, 2, 5, 10, then every 20 minutes. Unchanged |
| The owner sends something or opens Friends | Tries at once by the best path, whatever the back-off says. Unchanged |
| A nap is due | Tells the phone (`sleep`), drops the link, naps. Unchanged otherwise |

## 3. Synchronizing after a gap

What can be waiting, and where:

| Thing | Waits on | For how long | How it is made safe |
|---|---|---|---|
| Messages the owner sent | The toy: the message ledger in the settings store, flagged "not handed over" | Until handed over. Survives restarts | Today: resent after a restart, can duplicate. Proposed: the same sealed request is repeated, so the relay acts once |
| Messages from friends | The relay | 14 days, 20 per unit | Today: deleted on delivery, can be lost. Proposed: redelivered until acknowledged |
| Lines to say, tunes | Asked for only when running low | | Losing an answer costs nothing: it asks again |
| The unit's report | Nowhere: each one replaces the last | | |
| The clock | The toy guesses forward from the last set | | A guessed date is marked as a guess in the diary and corrected when the clock is next set |
| Needs, XP, the diary | The toy only | | Never synchronized. See `DATA_MODEL.md` |
| Diary backup (planned) | The toy makes a new one when the diary has changed and a path is up | | The relay keeps the last few; the toy's copy always wins |

Order after reconnecting: **clock first** (certificates and diary dates depend on it), then the relay
exchange, then weather. One exchange carries everything due; the toy does not replay a backlog call by call.

**The phone holds no queue.** If the phone had fetched messages while the toy slept, it would need its own
credential, its own storage and its own delivery guarantees, and a lost or swiped-away app would hold a
child's messages hostage. It can be added later behind an owner grant if latency proves to matter.

## 4. Travel

The goal: carry it anywhere for a week and never see Setup.

| Piece | State |
|---|---|
| The scene and weather follow the toy (place worked out from the internet connection) | Built |
| Away from WiFi the radio backs off instead of draining the battery | Built (v0.11) |
| Coming back in range reconnects within minutes of a touch | Built (v0.11.1) |
| Remember three WiFi networks (home, a relative's, a hotspot) | Planned. The toy saves one today |
| The phone link as the path when no saved network is near | Proposed here |
| Place and time zone from the phone | Proposed here |
| A nap that movement does not interrupt (so a pocket does not keep it awake) | Built, switched off until proven on a key ring |

Rules that keep travel from needing a reset:

- Joining a new network never forgets an old one. The oldest-used is dropped only when a fourth is added.
- A changed time zone moves the clock, not the diary: memories keep the local date they happened on.
- A phone's place replaces the toy's own guess only while that phone is connected; the last known place is
  kept for WiFi visits afterwards.

## 5. Time, weather and place from the phone

| Item | What the toy accepts | Guard |
|---|---|---|
| Time (`time.set`) | UTC seconds and the UTC offset | Only over a paired, encrypted link. Refused if earlier than the firmware's build date or more than a day ahead of a time the toy got from NTP in this run |
| Weather (`wx.set`) | Temperature, the weather service's code, wind, gusts, when it was fetched | Ignored if older than an hour. The toy turns it into one of its ten kinds of weather itself, by the same rule as today |
| Place | Latitude and longitude to one decimal (about 10 km), and a region name | The toy uses the region to pick the scene exactly as it does today. Nothing finer is ever sent or stored |

For the app: the toy uses Open-Meteo's `current` fields `temperature_2m`, `weather_code`, `wind_speed_10m`,
`wind_gusts_10m` in Fahrenheit and miles per hour, and `utc_offset_seconds`. The app may fetch from any
source as long as it sends the same terms. **The phone's precise location must not leave the phone:** round
before asking a weather service.

## 6. WiFi setup and updates

**Setup through the app** replaces the hardest step of ownership: finding the toy's setup network and its
captive page. The toy scans, the app shows what the toy sees, the owner types a password once.

- iOS will not tell an app the phone's own WiFi password, and reading even the network's name needs an
  entitlement and location permission. So the list comes from the toy, and the password is typed.
- The toy sees only 2.4 GHz. If the home network is 5 GHz only, it will not appear. The app has to say so in
  plain words, because this is the commonest setup failure today.
- The captive page stays. It is the only way in for an owner with no iPhone.

**Updates stay on WiFi.**

- The path is proven: certificate-checked download, checksum, automatic rollback, per-unit staging.
- A firmware file is 1.7 MB. Over Bluetooth GATT that is several minutes with the app in the foreground and
  the screen on, and an interrupted transfer has to resume. It is a project of its own.
- What the app does instead: makes sure the toy has a WiFi network (including the phone's hotspot), shows
  "an update is waiting", and can ask for a check now (`ota.check`).
- Consequence, stated plainly: **a toy that never sees WiFi never updates,** app or no app. The app should
  tell the owner when its toy is more than a few versions behind.
- A later option is a bulk channel (L2CAP) for updates. Not before the rest has been proven.

## 7. What iOS allows

Confirmed from Apple's documentation and technical notes; the app engineer should verify against the
current OS.

| Fact | Consequence |
|---|---|
| An app with the `bluetooth-central` background mode keeps a pending connection and is woken when it completes | The phone link can come up with the app in the background |
| With state restoration iOS relaunches the app for Bluetooth events after it removed the app from memory | Works across days, as long as the owner did not quit the app |
| **A force-quit app is not relaunched** (iOS 26 relaxes this for apps using AccessorySetupKit) | For many owners, especially children, the phone link will silently stop. The toy must not depend on it |
| Switching Bluetooth off and on, or restarting the phone, stops relaunch until the app is opened | The same |
| Background time after a wake-up is short (plan for about 10 seconds) | A carried relay exchange must fit: one request, a 7-second model call at worst on the relay's side. The toy's timeout for `relay.carry` is 20 s; **the app should start a background task and answer `offline` if it is about to be suspended** |
| An app cannot scan in the background without naming service UUIDs, and such scans are slow | Reconnect by pending `connect()`, never by scanning |
| iOS chooses the MTU; the app can only read it | Frames are sized from what iOS reports |
| iOS hides the peripheral's address and gives the app its own identifier for it | The app knows a toy by that identifier and by the unit ID from `hello` |
| An app cannot remove a bond (Core Bluetooth); AccessorySetupKit can remove the accessory | See the stale-bond trap in `BLE_PROTOCOL.md` |
| iOS may delay or refuse background network requests (Low Power Mode, poor signal). Not characterized | A carry can time out for reasons nobody can see. It is retried |

## 8. What the toy's radio, memory and battery allow

### Battery: what the measured numbers already say

- Awake, the toy uses a full 1,100 mAh in about 8.5 hours: **about 130 mA on average.** The screen and the
  processor drawing pictures are nearly all of it.
- At home, WiFi is on for 3 to 7% of awake time. So today's radio is a few milliamps of that average.
- **Therefore no radio choice can make an awake toy last noticeably longer.** Replacing WiFi visits with
  Bluetooth might win back a few percent of awake time. It cannot win back the screen.
- Napping, the toy uses about 3% an hour: **about 33 mA on average,** which is already high for light sleep
  and is the cheapest state the toy has. Anything Bluetooth does during naps is added to the number that
  decides whether a toy lasts the night.
- Where Bluetooth can plausibly help the battery: away from home, where each failed look for WiFi keeps the
  radio on for about 20 seconds. v0.11's back-off already cut that from 28% of awake time to about 3%.

So the honest case for Bluetooth is **setup, reach and a clock when away,** not battery life.

### The radio

- One radio. WiFi and Bluetooth take turns (confirmed, Espressif). A WiFi join starves a Bluetooth link for
  up to seconds.
- Bluetooth through light sleep needs a controller built for it and an accurate sleep clock (confirmed,
  Espressif). Whether the stock Arduino core is built that way is unknown. The design assumes no Bluetooth
  in naps.

### Memory

- Flash: fits. 62% of the slot with the core's BLE compiled in (measured by a build).
- Static memory at start: about 2 KB more (measured by the same build).
- **Running memory: not measured.** A Bluetooth host and controller typically want tens of kilobytes of
  internal memory. A certificate-checked HTTPS request wants about 40 to 50 KB for its handshake. The last
  reading of free internal memory was about 205 KB, on a much older firmware. All three at once is the case
  to measure.
- The settings store must also hold bonds. Its free space has never been read on a real unit.

### A rule that follows from all this

**A unit with no bonded phone does not start the Bluetooth stack at all,** except while its owner has
pairing mode open. An owner who never uses the app pays nothing: no advertising, no memory, no battery.

## 9. How the trade-offs get measured

Nothing here ships on belief. All measurements are on development boards with a build that gift units never
receive.

### Instruments

| Tool | Gives | Notes |
|---|---|---|
| The toy's battery log (serial keys `M`, `L`) | Voltage-based percent each minute | Already built. Coarse: no fuel gauge. Good for "hours to empty" |
| An inline current meter at the battery connector (a power profiler that can source 3.8 V is ideal) | Milliamps over time, and charge used per event | **Needed for per-event numbers. The project does not have one yet** |
| Serial key `P` | Milliseconds per picture, piece by piece | Already built |
| A memory print (to add) | Free and lowest-ever internal memory | Printed at each state below |
| Time-stamped logs on both sides | Reconnect delays | The toy's serial log and the app's log, with a shared marker (section 9.3) |

### 9.1 Battery and memory, on the toy

| # | State | Compared with | Question it answers |
|---|---|---|---|
| B1 | Nap, Bluetooth code compiled in, stack not started | v0.11 nap | Does merely shipping the code cost anything? Must be zero |
| B2 | Awake and idle, stack started, advertising once a second | awake idle, v0.11 | Cost of waiting for the phone |
| B3 | Awake and idle, phone connected at the long interval | B2 | Cost of holding a link |
| B4 | One relay exchange by a WiFi visit | | Charge used, start to radio off |
| B5 | The same exchange carried by the phone, link already up | B4 | Is the phone path cheaper per exchange, and by how much |
| B6 | A nap that wakes every 5 minutes to advertise for 2 seconds | B1 | What "reachable while napping" would cost a night |
| B7 | Eight hours carried with no WiFi, phone in the same pocket | the same day on v0.11 | Hours to empty, the only number an owner feels |
| M1 to M3 | Memory: stack idle; link up; link up during a WiFi visit with a checked HTTPS request | | Does it all fit at once |
| F1 | Milliseconds per picture with a link up and idle, and during a carry | v0.11.18's 32 ms | Does the picture stay at 30 a second |

### 9.2 Behavior, on the phone

Twenty wakes of the toy in each state, recording whether the link came up and how long it took:

| App state | Expected |
|---|---|
| Foreground | Connects in a second or two |
| Background, recently used | Connects; perhaps slower |
| Suspended for hours, phone locked | Connects through state restoration |
| Removed from memory by iOS | Connects through state restoration |
| Force-quit by the owner | Does not connect (connects on iOS 26 with AccessorySetupKit, if Apple's note holds) |
| Bluetooth toggled, app not opened since | Does not connect |
| Phone restarted, not unlocked | Does not connect |

And for each state where it connects: does a carried relay exchange finish inside the background time.

### 9.3 A shared marker

Every session starts with `hello`, and the toy's answer carries `boot` (its start-up count) and `now`. Both
sides print them. That one line lets two logs taken on two devices be laid side by side by the one person
who has both in his hands.

### 9.4 What the numbers decide

| Result | Decision |
|---|---|
| B1 above zero | The stack is being started when it should not be. Fix before anything else |
| M3 does not fit | Bluetooth is shut down during WiFi visits. The app sees short drops. Acceptable |
| F1 above 33 ms | The link's work moves off the drawing core or the interval gets longer. No release until it holds 30 |
| B5 not clearly cheaper than B4 | WiFi goes first when both are up. The phone link is for when WiFi is absent |
| B3 costs more than a few percent of awake time | Drop the link after each exchange instead of holding it |
| B6 costs more than about an hour of a night | No advertising in naps, permanently |
| B7 no better than v0.11 | Say so. The app is then for setup and management, and the "keychain gets online through the phone" promise is not made |
| Background connects fail often in "suspended" | The gateway is unreliable in practice. Same conclusion as above |

## 10. When things fail

| Failure | Seen by | What happens |
|---|---|---|
| Phone out of range mid-carry | Toy: timeout | Same sealed request next time, by any path |
| Relay down | App: HTTP error. Toy: `offline` with `retry_ms` | Back-off as for failed WiFi |
| The app is quit | Toy: nobody connects | It never notices. WiFi schedule carries on |
| The toy restarts mid-session | App: disconnect | `hello` again. `boot` in the answer has gone up, which tells the app to refresh everything |
| Clock unknown and only a phone path | Toy | Accepts `time.set`, or the relay's `now` line in a sealed answer |
| Clock unknown and only WiFi | Toy | NTP, as today. Until then no certificate can be checked, so no relay and no updates. Unchanged |
| WiFi password changed at home | Toy: joins fail | Reports `wifi_ok_s` growing in `status.get`. The app can offer to set it again |
| Two phones want the toy | Toy | One at a time. The second waits |
| Firmware and app speak different majors | App, from Info | Says which side to update. Does not pair |

## 11. Open questions

1. Is holding the link while awake worth it, or should the toy connect, exchange and drop? (B3)
2. Advertising in naps: ever? (B6)
3. Should the relay's `now` line be the clock of last resort over WiFi as well? It would let a unit with a
   dead NTP path still date memories, but a certificate still cannot be checked without a clock first.
4. Three saved networks: is that the right number, and does the phone's hotspot deserve a slot of its own?
5. Android. Nothing here is iOS-only on the toy's side, but nobody owns an Android app.
