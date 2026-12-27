# proto8 - firmware v11 (third-review fixes)

New folder so `proto7/` (v10) is untouched. Sketch: `tiga_main_v11/`.
Ships with app `app-pwa/v09/`. Compile-checked with `arduino-cli` (esp32 core 3.3.12):
42% flash, 17% RAM. Not yet on the breadboard.

## What changed from v10

| Area | v10 | v11 |
|---|---|---|
| Fall detection (A3) | one reading below 0.5 g 250 ms after a spike | free fall (below 0.45 g for 80 ms) -> impact (>= 2.0 g within 2 s) -> stillness near 1 g (|g-1| <= 0.20 for 1.5 s within 5 s) -> "Are you OK?" countdown |
| Fall markers | `fall_candidate_confirm` / `fall_candidate_ignored` | adds `fall_freefall ms=...`, `fall_impact peak=...G`; an impact spike with no free fall (above 3.0 g, debounced 3 s) only logs `fall_candidate_ignored` |
| Heart-rate alarm (A8) | watch: 45/110 for 15 s; app: 40/150 for 30 s | one rule for both: below 45 for 30 s, or above 140 for 30 s while not walking (cadence under 60/min). Watch logs `hr_emergency` |
| Clear log (E) | BTN2 3 s erased straight away | BTN2 3 s opens "Clear the log?"; a second 3 s hold within 10 s confirms (BTN1 keeps it) |
| WiFi export (E) | open to anyone on the same WiFi | random 4-digit code shown on the watch; `/`, `/log.csv`, `/status` need `?k=CODE`, else code prompt or 403 |
| BLE protocol | 10 | 11 (same 20-byte packet, diag packet and ack characteristic; byte 16 = 11) |
| `[JSON]`, `/status` | `v: 10`, `fw: 10` | `v: 11`, `fw: 11` |

Unchanged on purpose: pin map, I2C addresses, MAX30102 / BMP280 settings, step detection,
SpO2, floors, battery curve, log columns, alert handshake (SOS / fall still wait for the
phone's confirmation), PWM dim, wake flag.

## Fall thresholds (one block near the top of the sketch)

```
FALL_FREEFALL_G       0.45f   // below this = free fall
FALL_FREEFALL_MS       80UL   // free fall must last this long
FALL_IMPACT_G          2.0f   // impact peak after a free fall
FALL_IMPACT_WINDOW_MS 2000UL  // impact must arrive within this
FALL_STILL_DEV         0.20f  // |g - 1.0| under this = still
FALL_STILL_MS        1500UL   // stillness this long confirms the fall
FALL_STILL_WINDOW_MS 5000UL   // give up if not still by then
FALL_IMPACT_LOG_G      3.0f   // log an impact spike (no free fall) above this
```

Tune from the five mattress drops (B5 in `docs/tests/FIELD_TEST_PROTOCOL.md`): the log
markers and the `[FALL]` / `[FALL?]` Serial Monitor lines give the free-fall time and
the impact peak for each drop.

## Files

| File | Job |
|---|---|
| `tiga_main_v11/tiga_main_v11.ino` | setup, loops, fall state machine, shared HR rule, clear-log confirm, screen, serial |
| `tiga_main_v11/tiga_log.h` | 1 Hz CSV log, markers, cached size, boot/session counters, wake flag |
| `tiga_main_v11/tiga_ble.h` | BLE service: data packet, diag packet, ack characteristic (protocol 11) |
| `tiga_main_v11/tiga_http.h` | WiFi CSV export behind the 4-digit code (`/`, `/log.csv`, `/status`) |
| `tiga_main_v11/tiga_persist.h` | NVS snapshot (same as v10) |
| `tiga_secrets.example.h` | copy to `tiga_main_v11/tiga_secrets.h`, fill in WiFi; never committed |

## Build

Board LilyGO T-Display-S3 (16M flash / OPI PSRAM / "16M Flash (3MB APP/9.9MB FATFS)" /
USB CDC on boot). Libraries as v10: SparkFun MAX3010x 1.1.2, TinyGPSPlus, Adafruit
BMP280, MPU6050, TFT_eSPI.

## Serial commands (115200)

`d` dump log, `c` clear log, `e` session report, `s` status line, `w` toggle WiFi export.
`c` still clears at once (it is a deliberate serial command); only the button asks twice.

## Test log format (v11)

Same 30-column header as v10. New marker labels:

```
# fall_freefall ms=220 up_s=75 session=2 boot=5
# fall_impact peak=2.60G up_s=76 session=2 boot=5
# fall_candidate_confirm up_s=78 session=2 boot=5
# hr_emergency up_s=120 session=2 boot=5
```

## Alarm rule (shared with the app)

Low: HR below 45 bpm for 30 s. High: HR above 140 bpm for 30 s while not walking
(cadence under 60 steps/min). The watch shows its heart-rate emergency screen and logs
`hr_emergency`; the app sends the family Telegram alert from the same live data using
the same four numbers (`HR_ALARM` in `index.html`).
