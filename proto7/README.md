# proto7 - firmware v10 (second-review fixes)

New folder so `proto6/` (v9) is untouched. Sketch: `tiga_main_v10/`.
Ships with app `app-pwa/v08/`. Compile-checked with `arduino-cli` (esp32 core 3.3.12):
42% flash, 17% RAM.

## What changed from v9

| Area | v9 | v10 |
|---|---|---|
| SOS screen | said "Help is being notified" and sent nothing | flags the phone (BLE status bit 5); says "notified" only after the phone confirms it sent Telegram; otherwise "not confirmed - CALL FAMILY NOW", and with no phone "No phone connected. Your family has NOT been told." |
| Fall screen | said "Family has been notified" unconditionally | flags the phone (status bit 6) and uses the same confirmation rule |
| BLE | protocol 9, data + diag characteristics | protocol 10, same 20-byte layout, status bits b5-b7, new **ack** write characteristic `beb54840-...` (1 byte: 1 = SOS confirmed, 2 = fall confirmed) |
| Piezo log | `piezo_pk` decayed 10% per 50 Hz sample | `piezo_pk` = highest delta since the previous log row (1 s peak hold) |
| Sleep / wake | wake counted as a reboot | wake keeps the boot counter and logs `# wake` |
| Log file | opened twice every second to check size | size cached in RAM, updated on each write |
| Backlight | on or off | PWM; clock/health screens dim after 10 s idle, any button returns to full |
| Markers | boot, session_reset, floor, fall_candidate, wifi_export | adds wake, sos_request, fall_alert, alert_ack, alert_dismissed |
| `/status`, `[JSON]` | no alert state | adds `alert` (0 none, 1 SOS, 2 fall) and `acked` |

Unchanged on purpose: pin map, I2C addresses, MAX30102 / BMP280 settings, heart-rate,
SpO2, step and fall detection algorithms, the 20-byte packet fields, sleep/wake pins.

## Files

| File | Job |
|---|---|
| `tiga_main_v10/tiga_main_v10.ino` | setup, loops, alert handshake, PWM backlight, screen, serial |
| `tiga_main_v10/tiga_log.h` | 1 Hz CSV log, markers, cached size, boot/session counters, wake flag |
| `tiga_main_v10/tiga_ble.h` | BLE service: data packet, diag packet, ack characteristic |
| `tiga_main_v10/tiga_http.h` | WiFi CSV export (`/`, `/log.csv`, `/status`) |
| `tiga_main_v10/tiga_persist.h` | NVS snapshot (same as v9) |
| `tiga_secrets.example.h` | copy to `tiga_main_v10/tiga_secrets.h`, fill in WiFi; never committed |

## Build

Board LilyGO T-Display-S3 (fqbn `esp32:esp32:lilygo_t_display_s3`, or esp32s3 with
16M flash / OPI PSRAM / "16M Flash (3MB APP/9.9MB FATFS)" / USB CDC on boot). Libraries
as v9: SparkFun MAX3010x 1.1.2, TinyGPSPlus, Adafruit BMP280, MPU6050, TFT_eSPI.

## Serial commands (115200)

`d` dump log, `c` clear log, `e` session report, `s` status line, `w` toggle WiFi export.

## Test log format (v10)

Same 30-column header as v9; `heap` and `heap_min` stay in bytes in the CSV (the app
reads them as KB since v08), and `piezo_pk` is now a 1 s peak hold.

```
# boot up_s=6 session=2 boot=4
# floor_up up_s=40 session=2 boot=4
# sos_request up_s=82 session=2 boot=5
# alert_ack up_s=84 session=2 boot=5
# wake up_s=9 session=2 boot=5
```

`# wake` means the watch woke from deep sleep; the boot counter did not change.

## Alert confirmation

The watch marks an alert active in BLE status byte 19 (b5 SOS, b6 fall, b7 confirmed).
The phone app writes `1` (SOS) or `2` (fall) to the ack characteristic only after
Telegram accepted the message; the watch then shows "Your family has been notified."
and logs `alert_ack`. Without that write the screen keeps telling the wearer to call
family now.
