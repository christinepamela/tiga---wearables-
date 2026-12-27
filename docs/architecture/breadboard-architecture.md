# TIGA: A Wrist-Worn Health Tracker for Older Adults (Breadboard Architecture)
### Breadboard architecture: the pre-PCB prototype (Proto 8, firmware v11, app v09)

Christine Pamela · Selangor, Malaysia · November 2026
Status: living document. New sections are added as the build grows. Revision log at the end.

---

## Abstract

TIGA is a wrist-worn tracker that reads heart rate, blood oxygen, motion, pressure and location, and sends them to a phone app that family can watch. It is built first for one person, a 67-year-old woman with diabetes. This paper describes the breadboard prototype that exists today: what it is for, how each part works, how the parts are wired, what the firmware and app do, what has been verified and what has not, and what must change before a printed circuit board (PCB). It is written so that someone with the parts and this document can build the same prototype from scratch.

TIGA does not measure glucose. It is not a medical device.

## 1. Purpose

The wearer should feel capable and calm. The family should feel reassured without having to ask. That means the watch shows the time and the major readings at a glance, raises an alert on a fall or a sustained abnormal heart rate, and keeps a record the wearer can show a doctor. The fall alert is new (v11) and has only been tuned on mattress drops so far: do not rely on it yet (sections 5.6 and 7). The design rules are in `../design.md`. This paper covers how the machine works.

The watch works as a digital watch on its own, but it is meant to be paired with the phone app. The phone holds the history, the reports and the family alerts. The watch holds the sensors.

## 2. System overview

Three parts, one direction of data.

```
 sensors ──I²C/UART/ADC──▶ ESP32-S3 firmware ──BLE notify, 1 Hz──▶ phone PWA ──▶ reports, Telegram alerts
                               │
                               ├─ screen, buttons, buzzer, vibration motor
                               └─ on-board log (flash) and snapshot (NVS)
```

1. **The watch** reads sensors, decides what is happening (worn, still, a possible fall, a heart rate alarm), shows it, and logs it.
2. **The link** is Bluetooth Low Energy. The watch sends one 20-byte packet per second. The phone does not control the watch yet.
3. **The phone app** is a single-file progressive web app. It stores five-minute summaries, draws the views, builds reports, and sends Telegram messages to family.

Nothing goes through a cloud server owned by TIGA. The Telegram bot token and chat ID live on the phone only.

## 3. Hardware

| Part | Role | Notes |
|---|---|---|
| LilyGO T-Display-S3 | Brain, screen, USB-C, battery charger | ESP32-S3R8, 16 MB flash, 1.9" 170×320 ST7789 |
| MPU6050 | Accelerometer and gyro: steps, stillness, falls | I²C 0x68, AD0 to GND |
| BMP280 | Air pressure: altitude, floors | I²C 0x76, SDO to GND, CSB to 3V3 |
| MAX30102 | Optical pulse: heart rate, SpO2, worn detection | I²C 0x57, INT unused |
| NEO-6M | GPS position | UART, not I²C |
| LM393 piezo module | Tap and knock detection | analog out A0 |
| 2 tactile buttons | Scroll and select | active-low |
| Passive buzzer | Audible alert | driven with tone() |
| Vibration motor | Silent alert | switched by a 2N2222 |
| 3.7 V 1000 mAh LiPo | Power | slide switch on the positive lead |

How each sensor works, in one line each:

- **MPU6050** measures acceleration on three axes. Steps are peaks in the acceleration magnitude. A fall in v11 is a free fall, then an impact, then stillness near 1 g. Stable means little movement for a while.
- **BMP280** measures air pressure. Pressure falls about 12 Pa per metre of climb, so a change in pressure gives a change in height, and a run of changes gives floors.
- **MAX30102** shines red and infrared light into the finger or wrist and measures how much comes back. Each heartbeat pulses the blood volume, so the infrared signal ripples at the pulse rate. Oxygenated and deoxygenated blood absorb red and infrared differently, and the ratio of the two gives SpO2.
- **NEO-6M** listens to satellites and reports position, time and satellite count. It needs sky. Indoors it usually has no fix.
- **Piezo** produces a voltage when it is flexed. A tap is a short spike.

## 4. Connections

![Signal wiring](proto3-schematic.svg)

**Figure 1.** Signal wiring. Source: `proto3-schematic.svg`.

### 4.1 Pins

| Function | GPIO | Notes |
|---|---|---|
| I²C SDA | 18 | shared by MPU6050, BMP280, MAX30102, 100 kHz |
| I²C SCL | 17 | shared |
| GPS TX to module RX | 43 | cross-over: watch TX goes to GPS RX |
| GPS RX from module TX | 44 | |
| Piezo A0 | 01 | ADC1 channel 0 |
| BTN1 (scroll) | 21 | hold 3 s: sleep. Also the wake pin |
| BTN2 (select) | 16 | hold 3 s twice: clear log (session reset, v11 asks twice). Both together: export |
| Buzzer | 13 | through 100 Ω |
| Vibration motor | 12 | through 1 kΩ to the 2N2222 base |
| LCD power | 15 | must be HIGH when running on battery |
| Backlight | 38 | HIGH is on; PWM dim after 10 s idle since v10 |
| Battery sense | 04 | internal divider, ADC |

Older notes in the repo give the piezo as GPIO02. The firmware uses GPIO01 (`#define PIEZO_PIN 1`). GPIO01 is correct.

### 4.2 Motor driver

The motor draws more current than a pin can give, so a transistor switches it. GPIO12 goes through 1 kΩ to the base of a 2N2222. The motor's positive lead goes to 3V3, its negative lead to the collector, and the emitter to GND. A 1N4148 diode sits across the motor with its banded end on the positive side. It absorbs the voltage spike when the motor switches off. Without it the spike can damage the transistor or reset the board. With the flat side facing you, the 2N2222 pins read E, B, C from left to right.

### 4.3 Power

The LiPo plugs into the T-Display's battery connector. A slide switch sits in the positive lead only, so it cuts the battery while USB still charges the cell. The rail measures 3.24 V. Each I²C sensor has a 0.1 µF capacitor at its power pins, and a 100 µF capacitor sits near the MAX30102, whose LEDs draw pulsed current.

### 4.4 Rules for the wiring

- Run all three I²C sensors on the same two wires. Their addresses differ, so they do not collide.
- Keep sensor wires short. Long breadboard wires caused one I²C lockup.
- The dev board has no I²C pull-up resistors. The breakout boards are assumed to carry them. This has not been measured. A PCB must add 4.7 kΩ pull-ups explicitly.
- The GPS cross-over trips people up. Watch TX goes to GPS RX, and watch RX goes to GPS TX.

## 5. Firmware

Current firmware is **v11** in `proto8/tiga_main_v11/` (section 5.6). It is an Arduino sketch plus four headers. Earlier versions stay in their own folders (`proto5/` v8, `proto6/` v9, `proto7/` v10) and are described in 5.4 and 5.5. The behaviour notes in 5.1 are the v11 ones.

| File | Job (v11) |
|---|---|
| `tiga_main_v11.ino` | Setup, sensor loops, fall and heart-rate alarms, screen, serial output |
| `tiga_ble.h` | BLE service: 20-byte data packet, 16-byte diag packet, ack characteristic |
| `tiga_log.h` | CSV log in flash (FFat), one row every second, `#` markers |
| `tiga_http.h` | WiFi CSV export behind a 4-digit code |
| `tiga_persist.h` | Snapshot to NVS every 60 s, dumped at boot |
| `tiga_secrets.h` | WiFi name and password. Never committed. Copy from `tiga_secrets.example.h` |

### 5.1 Behaviour

- **Boot.** WiFi connects once to fetch the time over NTP, then switches off. After that, time comes from the on-chip clock.
- **Heart rate.** The MAX30102 FIFO is drained at 100 Hz. Beats are found with SparkFun's `checkForBeat`. The sensor's built-in averaging is off (`sampleAverage = 1`) because setting it to 4 stopped beat detection.
- **Worn.** The watch counts as worn when the infrared level stays above 20000 for 3 seconds.
- **SpO2.** Computed as 110 − 25R over a window of 400 samples, re-evaluated every 100 samples. R is the red-to-infrared ratio. This is a rough linear approximation and is not calibrated.
- **Heart-rate alarm (v11).** One rule shared with the phone app: below 45 bpm for 30 s, or above 140 bpm for 30 s while not walking (cadence under 60 steps/min). Logs `# hr_emergency`.
- **Falls (v11).** Free fall (below 0.45 g for 80 ms), then an impact (at least 2.0 g within 2 s), then stillness near 1 g (|g - 1.0| under 0.20 for 1.5 s within 5 s) shows the "Are you OK?" countdown and flags the phone. Events are logged as `# fall_freefall`, `# fall_impact`, `# fall_candidate_confirm` or `# fall_candidate_ignored`. Impact spikes without a free fall never alert.
- **Serial.** A text summary plus one `[JSON]` line every 5 seconds.
- **Storage.** The flash log is dumped over USB (`d`), served over WiFi (Export WiFi, needs the 4-digit code), and saved to FFat. The NVS snapshot is printed at boot.

### 5.2 Build settings

- Board: LilyGo T-Display-S3. USB CDC On Boot: Enabled.
- Partition scheme: "16M Flash (3MB APP/9.9MB FATFS)". The log uses FFat, not LittleFS.
- ESP32 Arduino core 3.3.x.
- Libraries: SparkFun MAX3010x 1.1.2, TinyGPSPlus, Adafruit BMP280, MPU6050 (Electronic Cats), TFT_eSPI with the T-Display-S3 setup.

### 5.3 The BLE packet

Device name `TIGA-1`. Service `4fafc201-1fb5-459e-8fcc-c5c9c331914b`. Data characteristic `beb5483e-36e1-4688-b7f5-ea07361b26a8` (20 bytes per second), diag characteristic `beb5483f-...` (16 bytes per second, v9+), ack write characteristic `beb54840-...` (1 byte, v10+; 1 = SOS confirmed, 2 = fall confirmed). The table is the 20-byte data packet.

| Byte | Field |
|---|---|
| 0 | Heart rate |
| 1 | SpO2 |
| 2 | SpO2 valid |
| 3–4 | Steps (u16) |
| 5–6 | Altitude × 10 (i16) |
| 7 | Floors |
| 8 | Battery % |
| 9 | Worn |
| 10 | Falls |
| 11 | Stable |
| 12 | GPS fix |
| 13 | Satellites |
| 14–15 | Pressure × 10 (u16) |
| 16 | Packet version (11; 8 in proto5) |
| 17–18 | Taps (u16) |
| 19 | Status bits: b0 MPU, b1 MAX, b2 BMP, b3 piezo, b4 flash log, b5 SOS alert active, b6 fall alert active, b7 active alert confirmed by the phone (b5-b7 since v10) |

### 5.4 Firmware v9 (proto6, December 2026)

`proto6/tiga_main_v9/` is the verification build. `proto5/` stays as it was. The pin map,
I2C addresses and sensor algorithms are unchanged. What changed:

- Flash log at **1 Hz** with extra columns: session id, reboot counter, free and minimum
  heap, battery voltage (`bat_v` with `BAT_V_CAL`), raw IR, lat/lng, cadence, piezo peak,
  BLE sequence. `#` marker lines for boot, session reset, floor up/down, fall candidates
  and WiFi export. Cap 4 MB (about 8 h at 1 Hz).
- MPU6050 and piezo sampled at **50 Hz** (20 ms), slow sensors stay at 10 Hz, MAX30102
  FIFO still drained at its true 100 Hz. Steps need the 50 Hz rate to resolve a 0.5 s step.
- Floors no longer buzz the motor; the event is a log marker.
- A second BLE characteristic (`beb5483f-...`) carries a 16-byte diagnostics packet:
  sequence number, heap KB, minimum heap KB, reboots, session, cadence. Protocol byte 16
  is now 9. The 20-byte data packet is unchanged in layout.
- **WiFi CSV export** (`tiga_http.h`): MENU, Export WiFi (or serial `w`) joins the home
  WiFi and serves `/`, `/log.csv`, `/status` on port 80. Any button stops it.

The field test checklist is in `../../tests/FIELD_TEST_PROTOCOL.md`.

### 5.5 Firmware v10 (proto7, December 2026)

`proto7/tiga_main_v10/` carries the session-4 review fixes (steps 1-2). `proto6/` stays
as it was. The pin map, the sensors and the 20-byte packet layout are unchanged; byte 16
is now 10.

- **Honest SOS and fall screens.** Choosing SOS in the menu or letting the fall confirm
  countdown run out now sets an alert state (`ALERT_SOS` / `ALERT_FALL`) and logs
  `sos_request` / `fall_alert`. Status byte bits: b5 = SOS active, b6 = fall alert
  active, b7 = confirmed by the phone. A new write characteristic
  `beb54840-36e1-4688-b7f5-ea07361b26a8` accepts 1 byte from the app: 1 = SOS confirmed,
  2 = fall confirmed. The app writes it only after Telegram accepted the message
  (`alert_ack` in the log). Until then the screen says "not confirmed - call family
  now"; with no phone it says "no phone connected - call family now / your family has
  NOT been told". Dismissing clears the alert (`alert_dismissed`).
- **Piezo peak hold.** `piezo_pk` is now the highest delta since the previous log row
  (reset on each row), instead of a value that decayed 10% per 50 Hz sample.
- **Wake is not a reboot.** A `RTC_DATA_ATTR` flag set before deep sleep makes the next
  boot keep the boot counter and write `# wake` instead of `# boot`.
- **Log size cached in RAM** so the 1 Hz row does not open the file twice a second.
- **Backlight PWM dim.** The clock and health screens dim to duty 32/255 (5 kHz) after
  10 s without a button press; any press, or any other screen, is full. This makes the
  "screen dimmed" current-draw state real for C2/C3.
- **`/status`** adds `fw: 10`, `alert` and `acked`. `[JSON]` adds `alert` and `ack`.

### 5.6 Firmware v11 (proto8, December 2026)

`proto8/tiga_main_v11/` carries the rest of the session-4 review (steps 3-5). `proto7/`
stays as it was. Pin map, I2C addresses, sensor settings and the 20-byte packet layout
are unchanged; byte 16 is now 11.

- **Fall detection (A3).** The v10 rule needed one reading below 0.5 g 250 ms after the
  spike, and a person lying still reads about 1 g, so it almost never fired. v11 looks
  for a **free fall** below 0.45 g held 80 ms, then an **impact** of at least 2.0 g
  within 2 s, then **stillness** near 1 g (|g - 1.0| under 0.20 for 1.5 s, within 5 s
  of the impact). Thresholds are one block at the top of the sketch. Markers:
  `fall_freefall ms=...`, `fall_impact peak=...G`, then `fall_candidate_confirm` or
  `fall_candidate_ignored`. An impact spike with no free fall before it (above 3.0 g,
  debounced 3 s) only logs `fall_candidate_ignored`. Still to be tuned on real drops.
- **One heart-rate alarm rule for watch and app (A8).** Low: below 45 bpm for 30 s.
  High: above 140 bpm for 30 s while not walking (cadence under 60 steps/min). The
  watch shows its emergency screen and logs `hr_emergency`; the app sends the family
  alert for the same condition from the same live data.
- **Clear log asks twice.** BTN2 3 s on the clock or health screen opens a "Clear the
  log?" screen; a second 3 s hold within 10 s clears the session and the flash log
  (BTN1, or a short BTN2 tap, keeps it). This stops an accidental erase (E).
- **WiFi export code.** Each time the export starts the watch makes a random 4-digit
  code and shows it on screen. `/`, `/log.csv` and `/status` need `?k=CODE`; without it
  they show the code prompt or 403. Anyone else on the same WiFi can no longer pull
  the log and its GPS positions (E).
- `/status` reports `fw: 11`; `[JSON]` reports `v: 11`. The log file format is the same
  30 columns as v10.

## 6. Phone app

The app is `app-pwa/v09/index.html`, one file of plain JavaScript with a manifest and a service worker. It runs in a browser and installs to the home screen. It follows `../brand.md`: dark by default, light option, 16 px base (20 px large), 44 px targets, weights 400/500/600 only.

- **Connection.** Web Bluetooth. Android and desktop use Chrome or Edge; iPhone needs the Bluefy browser. Firefox on a computer has no Web Bluetooth and no Web Serial. The app keeps retrying a dropped link (backing off to 30 s, v09) and tells the family once when the watch has been out of range for 2 minutes.
- **Data.** Every source (live Bluetooth, the USB log, CSV, demo mode) is turned into one record shape, `tiga/1`, so every view works on any source. History is kept as five-minute buckets in the browser's local storage. Demo data is never saved. Steps and falls that happen during a Bluetooth drop are counted on reconnect; only a session reset on the watch clears the baselines (v09).
- **Alerts.** SOS is a two-second hold with a ten-second cancel window. Watch SOS and fall alerts are confirmed back to the watch only after Telegram accepted the message (v08+). The heart-rate family alert uses the same rule as the watch: below 45 bpm for 30 s, or above 140 bpm for 30 s while not walking (v09). Telegram answers `/update`, `/status` and `/hr` only while the app is open, and `/hr` refuses a reading older than 60 s (says how old it is instead).
- **Reports.** CSV, Share, Email and Print.
- **Self-test.** 36 checks, shown two ways: a plain view for the wearer and a detailed view for the builder.
- **Session review** (v07+, extended in v09). Loads a v9+ log (or a v8-style CSV) and shows a verdict, pass lines, metrics, a timeline and flagged moments. Markers are placed by file order and boot/session; heap is read from bytes as KB; USB download keeps the `#` markers.
- **USB log.** Downloaded over Web Serial (Chrome or Edge only). WiFi export needs the 4-digit code shown on the watch.

## 7. What is verified

| Item | State |
|---|---|
| v8 compiles, runs, shows readings | Verified |
| v9 compiles and ran on the breadboard; v10 and v11 compile (42% flash, 17% RAM) | v9 on hardware; v10 app and v11 firmware compile-checked and headless-tested only, not yet on hardware |
| Fall detection (v11 rule) | Not tested on real drops yet. Tuned only when the 5 mattress drops are logged (B5); do not rely on it |
| Heart-rate alarm rule shared by watch and app (v11) | Code only, not triggered on hardware |
| Flash log writes and dumps over USB | Verified |
| BLE connects from Bluefy to the app | Verified |
| Heart rate on a finger | Verified, but only on a finger, and spikes are not checked against a reference |
| Pressure, motion, GPS (outdoors) | Seen working |
| SpO2 | Plausible numbers, not calibrated |
| Heart rate on a wrist | Not tested |
| Battery life | Not measured. Estimated 12–18 hours |
| Telegram alerts end to end | Works while the app is open |

## 8. Limits and risks

1. **Wrist signal.** A finger gives a strong optical signal. A wrist gives a much weaker one, and motion adds noise. Everything heart-related must be retested on the wrist.
2. **SpO2 is not calibrated.** Treat it as a trend, not a measurement.
3. **Falls.** The v11 detector has only been tried on mattress drops so far and is not tuned on real falls.
4. **Battery.** Always-on display and a 100 Hz sensor loop are expensive. The target is 24–48 hours.
5. **Breadboard.** Loose jumpers cause odd faults. One I²C lockup happened. Do not read a glitch as a design flaw before checking the wires.
6. **Alerts depend on the phone.** If the app is closed or the phone is out of range, nothing is sent.
7. **iPhone.** Bluetooth works only through Bluefy.
8. **Not medical.** TIGA does not measure glucose and must not be used to make treatment decisions.

## 9. Dos and don'ts

**Do**
- Set GPIO15 HIGH at start-up, or the screen stays dark on battery.
- Keep `tiga_secrets.h` out of git. It is listed in `.gitignore`.
- Put the slide switch on the positive lead only.
- Test on a wrist as soon as the case allows.
- Change a shared WiFi password if it was ever committed.

**Don't**
- Don't set MAX30102 `sampleAverage` above 1 without retesting heart rate.
- Don't power the motor from a GPIO pin.
- Don't leave out the flyback diode.
- Don't use LittleFS with this partition scheme.
- Don't put the Telegram token or chat ID in the repo.
- Don't trust SpO2 or fall results as clinical facts.

## 10. Building it from scratch

1. Install the Arduino IDE, the ESP32 core 3.3.x, and the libraries in 5.2.
2. Select the board and the partition scheme from 5.2. Turn on USB CDC On Boot.
3. Wire the three I²C sensors to GPIO18 and GPIO17, powered from 3V3 and GND, with a 0.1 µF capacitor at each.
4. Wire the GPS, piezo, buttons, buzzer and motor driver as in Figure 1 and section 4.
5. Connect the battery through the slide switch.
6. Copy `tiga_secrets.example.h` to `tiga_secrets.h` and fill in the WiFi name and password.
7. Open `proto8/tiga_main_v11/tiga_main_v11.ino` and upload.
8. Open the serial monitor at 115200. `[TIGA] v11 boot complete`, `[LOG] ready` and each status bit in the summary should be on.
9. Host `app-pwa/v09/` over HTTPS (a copy is at https://christinepamela.com/tiga/v09/), open it in Chrome or Edge (or Bluefy on iPhone), and tap Connect.
10. Press a finger on the MAX30102. After about 3 seconds the watch counts as worn and heart rate appears.

## 11. Path to PCB

The breadboard proves the idea. A board must make it small, repeatable and reliable.

- **No LilyGO.** The T-Display-S3 is a dev board and too big for a wrist. The custom board carries the processor itself (an ESP32-S3 module), its own display, charger, battery gauge and sensors, all placed by us.
- **Display first.** The display size decides the board size and the watch face canvas. Faces are designed to that screen, and the screen is picked so the faces work. Target: a rectangle, smaller than the LilyGO and less square than a phone-style watch. Pixel size to be decided.

- **Form.** Rectangular (decided). About 35×40 mm or smaller, all surface-mount, with the battery and charger built in.
- **Electrical fixes.** Add 4.7 kΩ I²C pull-ups. Add a 10 kΩ and 0.1 µF filter on the piezo input. Add a battery fuel gauge instead of the crude voltage reading.
- **Battery.** Move from 1000 mAh to about 200–300 mAh so the watch is wearable. Re-measure runtime.
- **Charging.** USB-C at first. Wireless charging later.
- **Case.** 3D print first.
- **Sensor ideas for a later proto.** Light sensor (BH1750), contactless temperature (MLX90614), skin conductance. Humidity and O2 sensors are dropped.
- **Software later.** Over-the-air updates. Analog watch faces.
- **Order.** Ten boards first. Bare boards printed locally in Malaysia are under RM100 for ten. Assembly cost is not yet known. Prefer a vendor that prints and assembles in one order. Budget is open, so spend only where a test needs it.

Order of work: clean up the app, run hardware and software tests, draw the schematic and bill of materials in KiCad, choose a vendor, build a watch for testing with Agnes.

## 12. Revision log

| Date | Change |
|---|---|
| 2026-11-27 | First version. Covers Proto 5, firmware v8, PWA v2 (app-pwa/v06). |
| 2026-12-17 | Section 5.4 added: firmware v9 (proto6) and the field test protocol. App v07 follows the brand and adds Session review. |
| 2026-12-27 | Section 5.5 added: firmware v10 (proto7) and app v08 - honest SOS/fall alert handshake (BLE ack characteristic), piezo peak hold, wake is not a reboot, log-size cache, PWM screen dim. |
| 2026-12-27 | Section 5.6 added: firmware v11 (proto8) and app v09 - fall detection free fall/impact/stillness (A3), one shared heart-rate alarm rule (A8), clear-log asks twice, WiFi export 4-digit code, app keeps retries/steps/falls across BLE drops, "No reading yet", stale `/hr` refused, 44 px targets and light-theme contrast, Fetch box removed. Sections 5, 6 and 10 now describe v11/v09; B5 (mattress drops) added to the freeze list. |

## References

1. S. Nakamoto, *Bitcoin: A Peer-to-Peer Electronic Cash System*, 2008. Inspiration for the form of this paper.
2. LilyGO T-Display-S3 documentation.
3. Datasheets: MPU6050, BMP280, MAX30102, u-blox NEO-6M, LM393.
4. SparkFun MAX3010x library, `checkForBeat`.