# app-pwa v08

New folder so `v07/` is untouched. Same one-file app (`index.html`) with manifest,
service worker and brand icons. This is the second-review fix release for firmware
v10 (`proto7/`); it still reads v8 and v9 logs and packets.

## What is new from v07

1. **Honest SOS and fall alerts from the watch (firmware v10).** The watch sets a
   flag in the BLE status byte (b5 SOS, b6 fall) and keeps its screen on "call family
   now". The app sends the Telegram message and writes a confirmation to the watch's
   new ack characteristic (`beb54840-...`) **only if the message was really sent**.
   The watch then changes to "family has been notified". Not set up or offline: the
   watch keeps telling the wearer to call. The app retries every 8 s while the flag
   is up and the confirmation was not given.
2. **Heap read as KB (B1).** The CSV and USB JSON carry heap in bytes; the Review
   page read them as KB, so the 50 KB pass line could not fail. v08 divides by 1024.
3. **USB download keeps `#` markers (B2).** Boot, wake, floor, fall, alert and
   session markers stay in the saved and loaded CSV.
4. **Markers placed by file position (B3).** `up_s` restarts at 0 after a reboot or
   a wake, so a marker late in the log used to be drawn at the start. Markers now
   take the time of the rows around them, checked against the boot and session.
5. **v10 log markers in Review:** `wake` is shown as "woke from sleep (not a
   reboot)"; `sos_request`, `fall_alert` and `alert_ack` are flagged; flags of the
   same type within 20 s are merged.
6. **About / connection details** say app v08, protocol v10, and whether the
   connected watch supports alert confirmation.

## What is unchanged

Brand, typography (400/500/600 only, 16 px base, 20 px large), screens, the 36
checks, SOS hold, reports, Telegram commands, demo mode. Service worker cache is
`tiga-v4-0`.

## Hosting

Needs HTTPS (service worker, Web Bluetooth, Web Serial). A copy is published at
https://christinepamela.com/tiga/v08/ from the personal-site repo (`tiga/v08/`).

## Notes

- The browser blocks an HTTPS page from fetching a plain `http://` address on the
  local network. The watch address opens as a link/tab first; the CSV then loads
  through Open a saved log.
- Data contract in `tiga_schema.json` (v10 fields and the ack characteristic added;
  v9 and v8 fields unchanged).
