// ============================================================
// tiga_log.h - flash data log for TIGA v9 (proto6)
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
// counter), session start, floor up/down, fall candidates, WiFi export.
//
// Size cap: 4 MB (about 8 hours at 1 Hz). When full, logging stops
// rather than overwriting, and the dump says so.
// ============================================================
#pragma once
#include <FFat.h>
#include <Preferences.h>
#include <time.h>

#define LOG_FILE       "/tiga_log.csv"
#define LOG_MAX_BYTES  4000000UL

bool logOK   = false;
bool logFull = false;

// Boot and session counters live in their own NVS namespace so a
// crash loop is visible in the data (reboots column) and rows can be
// grouped per walk (session column).
Preferences sysPrefs;
uint16_t bootCount = 0;
uint16_t sessionId = 1;

void countersBegin() {
  sysPrefs.begin("tiga_sys", false);
  bootCount = (uint16_t)(sysPrefs.getUShort("boots", 0) + 1);
  sysPrefs.putUShort("boots", bootCount);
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

size_t logSize() {
  if (!logOK) return 0;
  fs::File f = FFat.open(LOG_FILE, "r");
  if (!f) return 0;
  size_t n = f.size();
  f.close();
  return n;
}

void logWriteHeaderIfNew() {
  if (FFat.exists(LOG_FILE)) return;
  fs::File f = FFat.open(LOG_FILE, "w");
  if (!f) return;
  f.println(LOG_HEADER);
  f.close();
}

void logBegin() {
  logOK = FFat.begin(true);          // true = format on first use
  if (!logOK) {
    Serial.println("[LOG] FFat mount failed - flash log disabled");
    return;
  }
  logWriteHeaderIfNew();
  logFull = (logSize() >= LOG_MAX_BYTES);
  Serial.printf("[LOG] ready, %u bytes stored (session %u, boot %u)\n",
                (unsigned)logSize(), sessionId, bootCount);
}

// A comment line (starts with #) so events show up in the data
void logMarker(const char* text) {
  if (!logOK || logFull) return;
  fs::File f = FFat.open(LOG_FILE, "a");
  if (!f) return;
  f.printf("# %s up_s=%lu session=%u boot=%u\n",
           text, millis() / 1000UL, sessionId, bootCount);
  f.close();
}

void logAppendRow() {
  if (!logOK || logFull) return;
  if (logSize() >= LOG_MAX_BYTES) {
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
           piezoPeakDelta);
  f.close();
}

void logDumpSerial() {
  if (!logOK) { Serial.println("[LOG] not available"); return; }
  fs::File f = FFat.open(LOG_FILE, "r");
  if (!f) { Serial.println("[LOG] no log file"); return; }
  Serial.println();
  Serial.println("=== TIGA LOG BEGIN ===");
  Serial.printf("# firmware=v9 session=%u boot=%u bytes=%u full=%d\n",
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
  logWriteHeaderIfNew();
}
