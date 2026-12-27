# TIGA field test protocol (pre-PCB gate)

Christine Pamela · December 2026 · Firmware v11 (`proto8/`) · App v09 (`app-pwa/v09/`)

This is the checklist that decides whether the breadboard prototype is good enough
to freeze into a PCB schematic and BOM. Run the same route **twice**. One good walk
proves nothing; repeatability is the gate.

TIGA is a wellness tracker, not a medical device. Nothing here is a clinical test.

---

## 1. What you need

| Item | For | Notes |
|---|---|---|
| Watch (breadboard, v11 firmware, on battery) | every test | Flash log on, screen on |
| DT 830B multimeter | battery voltage, current draw | DC volts for the cell, mA for current |
| Fingertip oximeter or phone-camera pulse app | reference heart rate | Or count your pulse for 60 s |
| Someone to count steps, or a counted route | step ground truth | 100 steps measured with a tape or counted aloud |
| Phone with the TIGA app (v09) and home WiFi | loading the log | Bluefy for live BLE, any browser for the log |
| Laptop with Chrome or Edge (optional) | USB dump | Firefox has no Web Serial; use WiFi export |

The MAX30102 is on the breadboard, so heart rate is measured **finger-on-sensor**
with the board tucked in a pocket or bag, not on the wrist. Say so in the notes: the
wrist result is still open until a case exists.

---

## 2. Before the first walk

1. **Flash v11** from `proto8/tiga_main_v11/` (copy `proto8/tiga_secrets.example.h` to
   `tiga_main_v11/tiga_secrets.h` with the WiFi name and password first; it is never committed).
   Board: LilyGO T-Display-S3, 16M flash / 3MB APP + 9.9MB FATFS, USB CDC on boot.
2. **Battery calibration.** Plug USB in, read the multimeter on the cell, and compare
   with `bat_v` in the Serial Monitor summary or the log. Set `BAT_V_CAL` in
   `tiga_main_v11.ino` so they agree (example: meter 3.90 V, log 3.75 V -> `1.04`).
   Re-flash. Write the two numbers below.
3. **Clear the log and start a fresh session (v11 asks twice):** hold BTN2 for 3 seconds
   on the clock screen. The watch shows **"Clear the log?"**. Hold BTN2 again within
   10 seconds to confirm; the screen shows SESSION RESET, which clears the flash log
   and bumps the session id. BTN1 (or a short BTN2 tap) keeps the log. This stops an
   accidental erase while the watch is being handled.
4. **Check the watch boots clean:** Serial Monitor 115200 shows `[TIGA] v11 boot
   complete`, `[LOG] ready`, `[BLE] Advertising as TIGA-1 (protocol v11)`.
5. Charge the pack to full. Note the start voltage.

```
Battery calibration:  meter _______ V   log _______ V   BAT_V_CAL _______
```

---

## 3. The route (run it twice, same way)

| Segment | Time | What to do |
|---|---|---|
| A. Seated baseline | 10 min | Sit quietly, finger on the MAX30102 (rest it gently, no pressing). Reference HR at minute 2 and minute 8. No steps should be counted. |
| B. Stairs down | 2 flights | Walk down two flights normally |
| C. Walk | 15 min | Out the door, a steady walk. Count or script 100 steps at one point. Reference HR at minute 5 and minute 10. GPS outdoors: it needs sky, keep the GPS antenna facing up. |
| D. Stairs up | 2 flights | Walk up the same two flights |
| E. Seated recovery | 5 min | Sit, finger back on the sensor. Reference HR at minute 1 and minute 4. |

Between A and B, note the time. Between segments say out loud what you are doing
so you can note the clock times on the sheet below.

**Stop and mark a note** if the screen freezes, the watch restarts, or the readings
look wrong. A bad walk with notes is still useful data.

---

## 4. Loading the log (option B: WiFi export)

1. Sit near the home router. On the watch: **MENU -> Export WiFi** (BTN2 to select).
   The watch joins the home WiFi and shows an address like `http://192.168.1.23` and
   a **4-digit code** (new in v11; it changes every time the export starts).
2. On the phone (or laptop): open that address in the browser. Type the 4-digit code
   shown on the watch and press Continue. Tap **Download log (CSV)**. The file is named
   `tiga_log_s<session>_b<boot>.csv`. Without the code the watch answers 403, so
   nobody else on the WiFi can pull the log and its GPS positions.
3. Open the TIGA app (v09) -> **Review** tab -> **Open a saved log** -> pick the CSV.
   (The old Fetch box is gone: an HTTPS page is not allowed to read a plain http://
   address on the home network.)
4. To stop the export: press either button on the watch. WiFi switches off.

Option A (USB, desktop Chrome or Edge only): **System -> Device data -> Download
watch log (USB)**, then it opens in Review. Firefox on a computer has no Web Serial
(and no Web Bluetooth): use Edge or Chrome for USB and the live connection, or WiFi
export and Open a saved log from Firefox. The Arduino Serial Monitor also works from
any browser: send `d` at 115200 and save the text between the BEGIN and END lines.

**Record from the Review page for each run:**

| Run | Date / time | Duration | Coverage % | Rows | Reboots | Lowest heap KB | HR valid % worn | Steps | Floors up/down | Falls | Battery start -> end | Runtime estimate | Verdict card |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 |  |  |  |  |  |  |  |  |  |  |  |  |  |
| 2 |  |  |  |  |  |  |  |  |  |  |  |  |  |

---

## 5. Pass lines (the gate)

Each test has a line to hit. A test passes only if the number is written down.

| # | Test | How | Pass line |
|---|---|---|---|
| A1 | Finger HR, seated 60 s vs reference | Segment A. Reference = oximeter or counted pulse | >= 90% of worn seconds have HR; median difference <= 5 bpm |
| A2 | HR while moving (finger) | Segment C | Valid % recorded; difference <= 10 bpm at the 2 checkpoints where the finger still reads. Finger contact will drop while walking: this is expected and recorded, not a fail |
| A3 | IR worn vs off | Log `ir` column | Worn: mean IR > 20000; off: clearly below (the firmware's 20000 threshold holds) |
| B1 | Steps, 2 x 100 counted | Segment C, twice | Error <= 5% each time |
| B2 | False steps, seated 5 min | Segment A or E | 0 steps |
| B3 | Stairs up/down, 2 flights each | Segments B and D | Floors up >= 1 and down >= 1; marker count within 1 of real; altitude change within 20% of real |
| B4 | False falls during walk | Segment C | 0 falls; any `# fall_candidate` marker is noted |
| B5 | Soft drops on a mattress (5) | Before the walk, separate session (procedure above) | >= 3 of 5 caught; mark which |
| C1 | Battery calibration | Section 2 | Meter and `bat_v` within 0.05 V after `BAT_V_CAL` |
| C2 | Current draw, 4 states | Section 6 | Numbers recorded for all four states |
| C3 | 2 h continuous run | At home, on battery, screen dim | Discharge curve recorded; runtime estimate >= 24 h |
| C4 | Charge check, 10 min from 3.4 V | USB-C, hand or IR check on board | Under 45 C, current recorded |
| D1 | BLE session 45 min (Bluefy) | App -> System -> Connect Bluetooth | 0 disconnects; BLE seq: 0 lost (shown on the System card) |
| D2 | Log scan for reboots and heap | Review page, Pass lines | Reboots 0; lowest heap >= 50 KB |
| D3 | Button wake from sleep | Hold BTN1 3 s to sleep, press again | Wakes on first press. v10+ logs a `# wake` marker and does not count it as a reboot |
| E1 | Piezo vs walking | Log `piezo_pk` column and `taps` | Walking peak vs a deliberate tap are separable (record both numbers). If not, the piezo leaves the PCB |

Record each result in the table below (Pass / Fail + the number).

**Before the walk, one quick alert check (v10/v11).** With the app open on the phone and Telegram set up, choose MENU -> SOS on the watch. The phone must send the message, then the watch changes to "Your family has been notified." Close the app (or turn Bluetooth off) and choose SOS again: the watch must say "No phone connected - CALL FAMILY NOW", never that help is coming. Dismiss with BTN2. The log shows `sos_request` and, once the phone confirmed, `alert_ack`.

**Before the walk, the mattress drops (B5, and the tuning data for A3).** Start a fresh
session on battery, then hold the breadboard about 1 m above a mattress and let it fall,
**five times**, about 30 s apart. Write down the clock time of each drop. What v11 should
do: each drop is a free fall (acceleration near 0 g), then an impact, then stillness
near 1 g; after about 1.5 s of stillness the watch shows **"Are you OK?"** with a 10 s
countdown. Press BTN2 if it is you to say "I'm fine". If the countdown runs out the
watch shows FALL and asks the phone to notify family (same handshake as SOS).

- Pass: **3 of 5 drops** show the "Are you OK?" screen. Note which ones did not.
- The log shows, per drop: `# fall_freefall ms=...`, `# fall_impact peak=...G`, then
  `# fall_candidate_confirm` (or `# fall_candidate_ignored`). The Serial Monitor prints
  `[FALL]` / `[FALL?]` lines with the same numbers.
- If drops are missed, the thresholds to tune are in one block at the top of
  `tiga_main_v11.ino` (`FALL_FREEFALL_G`, `FALL_FREEFALL_MS`, `FALL_IMPACT_G`,
  `FALL_STILL_DEV`, `FALL_STILL_MS`). Record the free-fall time and impact peak of
  the missed drops and we will tune from the log.
- A hard step or bump without a free fall before it only logs
  `# fall_candidate_ignored`; it never shows the confirm screen. **0 confirm screens**
  during the walk is pass line B4.

**Heart-rate alarms (A8).** The watch and the app now use one rule: below 45 bpm for
30 s, or above 140 bpm for 30 s **while not walking** (cadence under 60 steps/min).
After the stairs, the watch should no longer show a heart-rate emergency just because
walking raised the pulse. The watch logs `# hr_emergency` when its screen fires; the app
sends the family alert for the same condition.

---

## 6. Current draw with the DT 830B (C2)

Measure the current through the battery lead, in series. Put the meter on the
**mA** range and connect it in series with the cell's positive lead (dial on the
range above the expected value; if you see a small trickle, step down a range).
Record with USB unplugged.

| State | How to get the state | Measured mA |
|---|---|---|
| Screen dimmed / clock | Wait 10 s on the clock screen without pressing a button (v10 dims the backlight to 32/255); press a button to return to full |  |
| Screen on, active | Menu open |  |
| BLE + all sensors, no GPS | Normal running, phone connected |  |
| GPS on, fix | Outdoors with satellite lock |  |

Average current x hours gives capacity. Example: 15 mA average on a 300 mAh cell is
20 hours. This number chooses the PCB battery.

---

## 7. What the data means for the PCB

Freeze the schematic only when A1, B1, B2, B3, B4, **B5**, C1, D1, D2 and D3 pass twice
in a row (v11 adds B5, the mattress drops, so a detector that never fires cannot pass),
and C2 numbers are recorded. The numbers that go into the BOM come from:
- C2/C3 -> battery capacity; average current (v11: the "screen dimmed" state is a real
  PWM dim after 10 s on the clock screen).
- E1 -> piezo stays or leaves.
- Outdoors GPS fix time and satellites -> whether the NEO-6M stays or the phone takes location.

Anything that fails: write the number, tune the firmware one thing, run the same
route again.

---

## 8. Notes and surprises

| Run | Time | What happened |
|---|---|---|
|  |  |  |
