# proto6 - firmware v9 (the verification build)

New folder so `proto5/` (v8) is untouched. Sketch: `tiga_main_v9/`.

## What changed from v8

| Area | v8 | v9 |
|---|---|---|
| Flash log | one row per 10 s | one row per **1 s** |
| Log columns | 18 | 29: adds session, spo2_ok, cadence, bat_v, ir, lat, lng, heap, heap_min, reboots, seq, piezo_pk |
| Log markers | boot only | boot, session_reset, floor_up, floor_down, fall_candidate_*, wifi_export |
| Log cap | 400 KB (~16 h at 10 s) | 4 MB (~8 h at 1 s) |
| Motion | 10 Hz | **50 Hz** (steps, falls, tilt, balance, activity) |
| Piezo | 10 Hz | **50 Hz** |
| BLE | 20-byte data packet, protocol 8 | same packet, protocol 9 + a second 16-byte **diag** characteristic (seq, heap, min heap, reboots, session, cadence) |
| Floors | buzz the motor on every climb | no buzz; written to the log as markers |
| Battery | % only | % + voltage with calibration factor `BAT_V_CAL` |
| Export | USB serial dump (`d`) | USB dump **plus WiFi CSV server** |

Unchanged on purpose: pin map, I2C addresses, MAX30102 settings (average stays 1),
heart-rate and SpO2 algorithm, sleep/wake, screen layout, the 20-byte packet fields.

## Files

| File | Job |
|---|---|
| `tiga_main_v9/tiga_main_v9.ino` | setup, 50 Hz / 10 Hz / 100 Hz loops, screen, alarms, serial |
| `tiga_main_v9/tiga_log.h` | 1 Hz CSV log, markers, boot + session counters, USB dump |
| `tiga_main_v9/tiga_ble.h` | BLE service: data packet + diag packet |
| `tiga_main_v9/tiga_http.h` | WiFi CSV export (`/`, `/log.csv`, `/status`) |
| `tiga_main_v9/tiga_persist.h` | NVS snapshot (same as v8) |
| `tiga_secrets.example.h` | copy to `tiga_main_v9/tiga_secrets.h`, fill in WiFi; never committed |

## WiFi CSV export

On the watch: **MENU -> Export WiFi** (or send `w` on the serial port). The watch joins
the home WiFi and shows `http://<ip>`. Open that in any browser on the same network:

- `/` - page with a Download log button
- `/log.csv` - the whole flash log as CSV
- `/status` - one line of JSON (size, heap, session, boot, readings)

Any button on the watch stops the export and turns WiFi off again. The radio is only
on while export runs. BLE keeps advertising (expect a few missing log seconds while
WiFi joins).

## Serial commands (115200)

`d` dump log, `c` clear log, `e` session report, `s` status line, `w` toggle WiFi export.

## Build

Board LilyGO T-Display-S3, ESP32-S3, 16M flash, PSRAM OPI, partition
"16M Flash (3MB APP/9.9MB FATFS)", USB CDC on boot. Libraries as v8: SparkFun
MAX3010x 1.1.2, TinyGPSPlus, Adafruit BMP280, MPU6050, TFT_eSPI (T-Display setup).

Compile-checked with `arduino-cli` (esp32 core 3.3.12) before commit.

## Test log format (v9)

```
up_s,epoch,session,hr,spo2,spo2_ok,steps,cadence,alt_m,floors_up,floors_down,bat,bat_v,worn,ir,falls,p_hpa,taps,accel_g,balance,gps_fix,sats,lat,lng,dist_m,heap,heap_min,reboots,seq,piezo_pk
```

Marker lines start with `#`:

```
# boot up_s=0 session=2 boot=4
# floor_up up_s=88 session=2 boot=4
# fall_candidate_ignored up_s=120 session=2 boot=4
```

Battery calibration: measure the cell with a multimeter, compare with `bat_v` in the
log, and set `BAT_V_CAL` at the top of `tiga_main_v9.ino`.
