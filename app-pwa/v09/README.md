# app-pwa v09

New folder so `v08/` is untouched. Same one-file app (`index.html`) with manifest,
service worker and brand icons. This is the rest of the session-4 review (steps 3-5) for
firmware v11 (`proto8/`); it still reads v8, v9 and v10 logs and packets.

## What is new from v08

1. **Falls across a Bluetooth drop (A4).** `falls0` is no longer cleared when the BLE
   link reconnects, so a fall counter that rises while the phone was away is still
   alerted. The v10+ watch alert flag also stays in the packet until confirmed. The
   baselines only restart when the watch's session id changes (session reset).
2. **Reconnect retries reset (A5).** `bleTries` is reset on every successful connect;
   the app keeps retrying with a back-off up to 30 s instead of stopping after six
   drops, and sends one family alert when the watch has been out of range for 2 minutes.
3. **"No reading yet" (A6).** The status card no longer says "You're doing well" when
   the watch is worn but there is no heart-rate or oxygen reading.
4. **Stale Telegram /hr (A7).** `/hr` answers only with a reading from the last 60 s;
   otherwise it says how old the last reading is. `/update` marks non-live numbers as
   "Last reading (not live)".
5. **One heart-rate alarm rule (A8).** `HR_ALARM` in the app matches firmware v11:
   below 45 bpm for 30 s, or above 140 bpm for 30 s while not walking (cadence under
   60 steps/min). The Review page flags out-of-range HR the same way.
6. **Steps across a BLE drop.** Steps are bridged on reconnect (the 300-step cap is
   raised to 4 per second of gap), and only a session reset clears `prevSteps`.
7. **Design pass (C).** Regular-size targets are all at least 44 px (connection chip,
   SOS button, small and segment buttons, info buttons). Light-theme green and orange
   are darkened so every pair is at least 4.5:1 (`#116A33`, `#9A3412`).
8. **Cleanups (E).** The Fetch box is gone (an HTTPS page cannot fetch the watch's
   http:// address); the WiFi export instructions now mention the 4-digit code; the
   Firefox note says it has no Web Serial and no Web Bluetooth; the small duration
   label shows seconds ("40 s") instead of "0 min".
9. **v11 markers in Review:** `fall_freefall`, `fall_impact`, `hr_emergency` are flagged
   (the fall tuning markers help with the mattress drop test).
10. **Version strings** say app v09 and firmware protocol v11. Service worker cache is
    `tiga-v5-0`, registered as `sw.js?v=5`.

## What is unchanged

Brand, typography (400/500/600 only, 16 px base, 20 px large), the five screens, the 36
checks, SOS hold, reports, Telegram commands, demo mode, the watch alert handshake.

## Hosting

Needs HTTPS (service worker, Web Bluetooth, Web Serial). A copy is published at
https://christinepamela.com/tiga/v09/ from the personal-site repo (`tiga/v09/`).

## Notes

- Firefox on a computer: no Web Bluetooth and no Web Serial. Use Edge or Chrome for the
  live connection and USB download; Firefox works for WiFi export (open the address in
  a tab, type the code) and Open a saved log.
- Data contract in `tiga_schema.json` (v11 fields and markers added; earlier fields
  unchanged).
