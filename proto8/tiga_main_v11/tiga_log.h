// ============================================================
// tiga_log.h - flash data log for TIGA v11 (proto8)
// ============================================================
// One CSV row every second to /tiga_log.csv on FFat. The file survives
// reset, power off and battery swaps, so you can walk untethered and
// read the whole session back afterwards.
//
//   1. USB: plug in, open Serial Monitor at 115200, type  d  -> dump
//   2. WiFi: MENU -> Export WiFi -> open the address shown on the
//      screen in any browser -> /log.csv downloads (see tiga_http.h)
//
//   c = clear the log   (also cleared by the BTN2 session reset)
//
// Comment lines start with '#' and mark events: boot (with the reboot
// counter), wake, session start/reset, floor up/down, fall tuning
// (fall_freefall, fall_impact, fall_candidate_confirm/ignored),
// hr_emergency, alert handshake, WiFi export.
//
// Size cap: 4 MB (about 8 hours at 1 Hz). When full, logging stops
// rather than overwriting, and the dump says so.
//
// v10: the file size is cached in RAM (v9 opened the file twice every
// second), piezo_pk is the highest delta since the previous row (peak
// hold, not a decaying value), and a wake from deep sleep writes a
// "# wake" marker without bumping the reboot counter.
// v11: same 30 columns and file format; new marker labels only.
// ============================================================
#pragma once
#include <FFat.h>
#include <Preferences.h>
#include <time.h>

#define LOG_FILE       "/tiga_log.csv"
#define LOG_MAX_BYTES  4000000UL

bool   logOK    = false;
bool   logFull  = false;
size_t logBytes = 0;              // v10: cached file size, kept in step on every write

// Boot and session counters live in their own NVS namespace so a
// crash loop is visible in the data (reboots column) and rows can be
// grouped per walk (session column).
Preferences sysPrefs;
uint16_t bootCount = 0;
uint16_t sessionId = 1;

// v10: waking from deep sleep is not a reboot. This RTC flag survives
// deep sleep only, so a real reset or power cycle still counts a boot.
RTC_DATA_ATTR uint32_t rtcSleepWake = 0;
bool wokeFromSleep = false;

void countersBegin() {
  wokeFromSleep = (rtcSleepWake == 1);
  rtcSleepWake = 0;
  sysPrefs.begin("tiga_sys", false);
  if (wokeFromSleep) {
    bootCount = sysPrefs.getUShort("boots", 1);   // same boot, no increment
  } else {
    bootCount = (uint16_t)(sysPrefs.getUShort("boots", 0) + 1);
    sysPrefs.putUShort("boots", bootCount);
  }
  sessionId = sysPrefs.getUShort("session", 1);
  sysPrefs.end();
}

void sessionIdNext() {
  sysPrefs.begin("tiga_sys", false);
  sessionId = (uint16_t)(sessionId + 1);
  sysPrefs.putUShort("session", sessionId);
  sysPrefs.end();
}

const char* LOG_HEADER =
  "up_s,epoch,session,hr,spo2,spo2_ok,steps,cadence,alt_m,floors_up,"
  "floors_down,bat,bat_v,worn,ir,falls,p_hpa,taps,accel_g,balance,"
  "gps_fix,sats,lat,lng,dist_m,heap,heap_min,reboots,seq,piezo_pk";

size_t logSize() {                  // v10: cached, no file open
  return logOK ? logBytes : 0;
}

void logWriteHeaderIfNew() {
  if (FFat.exists(LOG_FILE)) return;
  fs::File f = FFat.open(LOG_FILE, "w");
  if (!f) return;
  f.println(LOG_HEADER);
  logBytes = f.size();
  f.close();
}

void logBegin() {
  logOK = FFat.begin(true);          // true = format on first use
  if (!logOK) {
    Serial.println("[LOG] FFat mount failed - flash log disabled");
    return;
  }
  logBytes = 0;
  logWriteHeaderIfNew();
  {
    fs::File f = FFat.open(LOG_FILE, "r");
    if (f) { logBytes = f.size(); f.close(); }
  }
  logFull = (logBytes >= LOG_MAX_BYTES);
  Serial.printf("[LOG] ready, %u bytes stored (session %u, boot %u)\n",
                (unsigned)logBytes, sessionId, bootCount);
}

// A comment line (starts with #) so events show up in the data
void logMarker(const char* text) {
  if (!logOK || logFull) return;
  fs::File f = FFat.open(LOG_FILE, "a");
  if (!f) return;
  f.printf("# %s up_s=%lu session=%u boot=%u\n",
           text, millis() / 1000UL, sessionId, bootCount);
  logBytes = f.size();
  f.close();
}

void logAppendRow() {
  if (!logOK) return;
  if (logFull) { piezoPeakHold = 0; return; }
  if (logBytes >= LOG_MAX_BYTES) {
    logFull = true;
    Serial.println("[LOG] full - logging stopped (send d to dump, c to clear)");
    return;
  }
  fs::File f = FFat.open(LOG_FILE, "a");
  if (!f) return;
  time_t now = timeSet ? time(nullptr) : 0;
  f.printf("%lu,%lu,%u,%.0f,%d,%d,%d,%d,%.1f,%d,%d,%.0f,%.2f,%d,%ld,%d,%.1f,%d,%.2f,%d,%d,%d,%.6f,%.6f,%.0f,%u,%u,%u,%u,%d\n",
           millis() / 1000UL, (unsigned long)now, sessionId,
           data.heartRate,
           data.spO2Valid ? (int)data.spO2 : 0,
           data.spO2Valid ? 1 : 0,
           data.steps, stepCadence, data.altitudeM,
           data.floorsUp, floorsDown,
           data.battery, data.batV,
           data.wearing ? 1 : 0, maxIrLast,
           daily.fallCount, data.pressureHPa,
           piezoTapCount, data.accelG, data.balanceScore,
           gpsData.hasFix ? 1 : 0, gpsData.satellites,
           gpsData.hasFix ? gpsData.lat : 0.0,
           gpsData.hasFix ? gpsData.lng : 0.0,
           gpsData.distanceM,
           (unsigned)ESP.getFreeHeap(), (unsigned)minFreeHeap,
           (unsigned)bootCount, (unsigned)bleSeq,
           piezoPeakHold);            // v10: highest delta since the previous row
  logBytes = f.size();
  f.close();
  piezoPeakHold = 0;                  // start the next 1 s peak window
}

void logDumpSerial() {
  if (!logOK) { Serial.println("[LOG] not available"); return; }
  fs::File f = FFat.open(LOG_FILE, "r");
  if (!f) { Serial.println("[LOG] no log file"); return; }
  Serial.println();
  Serial.println("=== TIGA LOG BEGIN ===");
  Serial.printf("# firmware=v11 session=%u boot=%u bytes=%u full=%d\n",
                sessionId, bootCount, (unsigned)f.size(), logFull ? 1 : 0);
  while (f.available()) {
    Serial.write(f.read());
    if ((f.position() & 0x3FF) == 0) delay(1);   // let the USB buffer drain
  }
  f.close();
  Serial.println("=== TIGA LOG END ===");
  Serial.println();
}

void logClear() {
  if (!logOK) return;
  FFat.remove(LOG_FILE);
  logFull = false;
  logBytes = 0;
  logWriteHeaderIfNew();
}
