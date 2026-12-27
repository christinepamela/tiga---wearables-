// ============================================================
// tiga_http.h - WiFi CSV export for TIGA v11 (proto8)
// ============================================================
// Option B: walk untethered, come home, let the watch join the home
// WiFi and serve its flash log over HTTP. No cable, no cloud, no
// tokens, no app store.
//
//   MENU -> Export WiFi   (or send  w  on the serial port)
//   The watch joins TIGA_WIFI_SSID and shows an address like
//       http://192.168.1.23/
//   Open that address in any browser on the same WiFi:
//       /                - page asking for the 4-digit code shown on the watch
//       /?k=CODE         - page with the Download button
//       /log.csv?k=CODE  - the whole flash log as CSV
//       /status?k=CODE   - one line of JSON (size, heap, session, boot)
//   Stop it from the watch (any button) or send  w  again.
//
// v11: every route needs the random 4-digit code generated each time the
// export starts (httpCode, shown on the watch screen). Without it anyone
// on the same WiFi could pull the log, including its GPS positions.
//
// The radio is only on while export runs; BLE keeps advertising.
// ============================================================
#pragma once
#include <WiFi.h>
// TFT_eSPI (smooth fonts) defines FS_NO_GLOBALS, which hides the global
// "FS" name that WebServer.h expects. Restore it for this header.
#ifdef FS_NO_GLOBALS
using fs::FS;
#endif
#include <WebServer.h>
#include <FFat.h>
#include "tiga_log.h"

WebServer httpServer(80);
bool     httpRunning  = false;
uint8_t  httpState    = 0;   // 0 stopped, 1 joining WiFi, 2 ready, 3 failed
String   httpIp       = "";
String   httpCode     = "";   // v11: random 4-digit code, shown on the watch screen
uint32_t httpRequests = 0;

bool httpCodeOK() {
  return httpCode.length() == 4 && httpServer.hasArg("k") && httpServer.arg("k") == httpCode;
}

void httpSendCodePrompt() {
  String h = F("<!doctype html><meta charset=utf-8><meta name=viewport content='width=device-width,initial-scale=1'>"
               "<title>TIGA export</title>"
               "<style>body{font-family:system-ui,sans-serif;background:#0a0a0a;color:#f5f5f0;margin:0;padding:24px;line-height:1.5}"
               "a.btn,button{display:block;width:100%;background:#4ade80;color:#0a0a0a;text-decoration:none;font-weight:600;"
               "border:0;padding:16px;border-radius:10px;text-align:center;margin:16px 0;font-size:16px}"
               ".m{color:#888;font-size:14px}input{width:100%;box-sizing:border-box;font-size:22px;padding:12px;"
               "border-radius:10px;border:1px solid #2a2a2a;background:#151515;color:#f5f5f0;text-align:center;letter-spacing:.3em}</style>"
               "<h1>TIGA log export</h1>"
               "<p class='m'>Type the 4-digit code shown on the watch screen.</p>"
               "<form method='get' action='/'><input name='k' inputmode='numeric' maxlength='4' pattern='[0-9]{4}' autocomplete='off' required>"
               "<button type='submit'>Continue</button></form>");
  httpServer.send(200, "text/html", h);
}

void httpHandleRoot() {
  httpRequests++;
  if (!httpCodeOK()) { httpSendCodePrompt(); return; }
  String h = F("<!doctype html><meta charset=utf-8><meta name=viewport content='width=device-width,initial-scale=1'>"
               "<title>TIGA export</title>"
               "<style>body{font-family:system-ui,sans-serif;background:#0a0a0a;color:#f5f5f0;margin:0;padding:24px;line-height:1.5}"
               "a.btn{display:block;background:#4ade80;color:#0a0a0a;text-decoration:none;font-weight:600;"
               "padding:16px;border-radius:10px;text-align:center;margin:16px 0}"
               ".m{color:#888;font-size:14px}code{color:#4ade80}</style>"
               "<h1>TIGA log export</h1>");
  h += "<p class='m'>Session " + String(sessionId) + " &middot; boot " + String(bootCount) +
       " &middot; " + String((unsigned)(logSize() / 1024)) + " KB";
  if (logFull) h += " &middot; LOG FULL";
  h += "</p><a class='btn' href='/log.csv?k=" + httpCode + "' download>Download log (CSV)</a>";
  h += "<p class='m'>Open the CSV in the TIGA app (Review &rarr; Open a saved log) or in any spreadsheet.</p>";
  h += "<p class='m'>Status: <code>/status?k=" + httpCode + "</code></p>";
  httpServer.send(200, "text/html", h);
}

void httpHandleCsv() {
  httpRequests++;
  if (!httpCodeOK()) { httpServer.send(403, "text/plain", "Wrong or missing code. The 4-digit code is on the watch screen."); return; }
  if (!logOK) { httpServer.send(503, "text/plain", "Flash log is not available on the watch."); return; }
  fs::File f = FFat.open(LOG_FILE, "r");
  if (!f) { httpServer.send(404, "text/plain", "No log file yet."); return; }
  size_t n = f.size();
  httpServer.sendHeader("Content-Disposition",
    "attachment; filename=\"tiga_log_s" + String(sessionId) + "_b" + String(bootCount) + ".csv\"");
  httpServer.sendHeader("Access-Control-Allow-Origin", "*");
  httpServer.streamFile(f, "text/csv");
  f.close();
  Serial.printf("[HTTP] sent log (%u bytes)\n", (unsigned)n);
}

void httpHandleStatus() {
  httpRequests++;
  if (!httpCodeOK()) { httpServer.send(403, "text/plain", "Wrong or missing code (add ?k=CODE)."); return; }
  String j = "{";
  j += "\"fw\":11,\"session\":" + String(sessionId);
  j += ",\"boot\":" + String(bootCount);
  j += ",\"up_s\":" + String(millis() / 1000UL);
  j += ",\"log_bytes\":" + String((unsigned)logSize());
  j += ",\"log_full\":" + String(logFull ? 1 : 0);
  j += ",\"heap\":" + String((unsigned)ESP.getFreeHeap());
  j += ",\"heap_min\":" + String((unsigned)minFreeHeap);
  j += ",\"time_set\":" + String(timeSet ? 1 : 0);
  j += ",\"worn\":" + String(data.wearing ? 1 : 0);
  j += ",\"steps\":" + String(data.steps);
  j += ",\"hr\":" + String((int)data.heartRate);
  j += ",\"bat\":" + String((int)data.battery);
  j += ",\"bat_v\":" + String(data.batV, 2);
  j += ",\"alert\":" + String((int)alertKind);
  j += ",\"acked\":" + String(alertAcked ? 1 : 0);
  j += ",\"clients\":" + String(httpRequests);
  j += "}";
  httpServer.send(200, "application/json", j);
}

void httpHandleNotFound() {
  httpServer.send(404, "text/plain", "Not found. Try / or /log.csv");
}

void httpStart() {
  if (httpState == 1 || httpState == 2) return;
  if (strlen(WIFI_SSID) == 0) {
    httpState = 3;
    Serial.println("[HTTP] no WiFi name set in tiga_secrets.h");
    return;
  }
  httpState = 1;
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Serial.printf("[HTTP] joining WiFi '%s' ...\n", WIFI_SSID);
  unsigned long t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 15000UL) delay(250);
  if (WiFi.status() != WL_CONNECTED) {
    httpState = 3;
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
    Serial.println("[HTTP] WiFi not connected - check name/password and that the watch sees the router");
    return;
  }
  httpIp = WiFi.localIP().toString();
  {
    char cb[8];
    snprintf(cb, sizeof(cb), "%04u", (unsigned)(esp_random() % 10000U));
    httpCode = cb;
  }
  static bool routesSet = false;
  if (!routesSet) {
    httpServer.on("/", httpHandleRoot);
    httpServer.on("/log.csv", httpHandleCsv);
    httpServer.on("/status", httpHandleStatus);
    httpServer.onNotFound(httpHandleNotFound);
    routesSet = true;
  }
  httpServer.begin();
  httpRunning = true;
  httpState = 2;
  Serial.printf("[HTTP] export ready at http://%s/ code %s\n", httpIp.c_str(), httpCode.c_str());
  logMarker("wifi_export");
}

void httpStop() {
  if (httpRunning) { httpServer.stop(); httpRunning = false; }
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
  if (httpState != 0) Serial.println("[HTTP] export stopped, WiFi off");
  httpState = 0;
  httpIp = "";
  httpCode = "";
}

void httpLoop() {
  if (httpRunning) httpServer.handleClient();
}
