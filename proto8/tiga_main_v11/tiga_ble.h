// ============================================================
// tiga_ble.h - BLE telemetry for TIGA v11 (proto8)
// ============================================================
// Service UUID:   4fafc201-1fb5-459e-8fcc-c5c9c331914b
// Data char:      beb5483e-36e1-4688-b7f5-ea07361b26a8  (notify, 1 Hz, 20 bytes)
// Diag char:      beb5483f-36e1-4688-b7f5-ea07361b26a8  (notify, 1 Hz, 16 bytes)
// Ack char:       beb54840-36e1-4688-b7f5-ea07361b26a8  (write, 1 byte)
//                 The phone writes 1 = SOS confirmed, 2 = fall confirmed,
//                 only after it actually sent the family alert. The watch
//                 shows "notified" only while status bit b7 is set.
//
// v10 keeps the 20-byte packet layout; byte 16 is now 11 and byte 19
// (status) uses three more bits for the alert handshake:
//   b5 SOS alert active (awaiting phone confirmation)
//   b6 Fall alert active (awaiting phone confirmation)
//   b7 The active alert was confirmed by the phone ("notified")
//
// The 20-byte packet keeps the v8 layout (so the old PWA still
// reads it) with the protocol version bumped to 10:
//   [0]     HR            uint8   bpm (0 = no reading)
//   [1]     SpO2          uint8   %   (0 = no reading)
//   [2]     SpO2 valid    uint8   0|1
//   [3-4]   Steps         uint16
//   [5-6]   Altitude x10  int16   metres, relative to start
//   [7]     Floors up     uint8
//   [8]     Battery       uint8   %
//   [9]     Worn          uint8   0|1
//   [10]    Falls         uint8
//   [11]    Stable        uint8   0|1
//   [12]    GPS fix       uint8   0|1
//   [13]    GPS sats      uint8
//   [14-15] Pressure x10  uint16  hPa
//   [16]    Protocol ver  uint8   11
//   [17-18] Piezo taps    uint16
//   [19]    Status bits   uint8   b0 MPU, b1 MAX30102, b2 BMP280,
//                                  b3 piezo, b4 flash log OK,
//                                  b5 SOS active (unconfirmed),
//                                  b6 fall alert active (unconfirmed),
//                                  b7 active alert confirmed by the phone
//
// The separate 16-byte diag packet carries what the 20-byte packet
// has no room for. The sequence number lets the app count dropped
// packets (a gap between received seq values = lost notifications).
//   [0-3]   Seq           uint32  +1 each packet
//   [4-5]   Free heap     uint16  KB
//   [6-7]   Min free heap uint16  KB
//   [8-9]   Reboots       uint16  boot counter since flash was set up
//   [10-11] Session id    uint16  +1 on each session reset
//   [12-13] Cadence       uint16  steps per minute (last 10 s)
//   [14-15] Reserved      uint16  0
// ============================================================
#pragma once
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>

#define TIGA_SERVICE_UUID    "4fafc201-1fb5-459e-8fcc-c5c9c331914b"
#define TIGA_DATA_CHAR_UUID  "beb5483e-36e1-4688-b7f5-ea07361b26a8"
#define TIGA_DIAG_CHAR_UUID  "beb5483f-36e1-4688-b7f5-ea07361b26a8"
#define TIGA_ACK_CHAR_UUID   "beb54840-36e1-4688-b7f5-ea07361b26a8"
#define TIGA_PROTOCOL_VER    11

BLEServer*         pServer      = nullptr;
BLECharacteristic* pDataChar    = nullptr;
BLECharacteristic* pDiagChar    = nullptr;
BLECharacteristic* pAckChar     = nullptr;
bool               bleConnected = false;

// The phone writes 1 (SOS) or 2 (fall) here after it has really sent
// the alert. alertAckFromPhone() lives in the sketch.
class TIGAAckCallbacks : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic* pChar) override {
    String v = pChar->getValue();
    if (v.length() >= 1) {
      uint8_t kind = (uint8_t)v.charAt(0);
      Serial.printf("[BLE] phone confirmed alert kind=%u\n", (unsigned)kind);
      alertAckFromPhone(kind);
    }
  }
};

class TIGAServerCallbacks : public BLEServerCallbacks {
  void onConnect(BLEServer* pSvr) override {
    bleConnected = true;
    Serial.println("[BLE] Client connected");
  }
  void onDisconnect(BLEServer* pSvr) override {
    bleConnected = false;
    Serial.println("[BLE] Client disconnected - advertising again");
    BLEDevice::startAdvertising();
  }
};

void bleSetup() {
  BLEDevice::init("TIGA-1");
  pServer = BLEDevice::createServer();
  pServer->setCallbacks(new TIGAServerCallbacks());

  BLEService* pService = pServer->createService(TIGA_SERVICE_UUID);
  pDataChar = pService->createCharacteristic(
    TIGA_DATA_CHAR_UUID, BLECharacteristic::PROPERTY_NOTIFY);
  pDataChar->addDescriptor(new BLE2902());   // required for notify
  pDiagChar = pService->createCharacteristic(
    TIGA_DIAG_CHAR_UUID, BLECharacteristic::PROPERTY_NOTIFY);
  pDiagChar->addDescriptor(new BLE2902());
  pAckChar = pService->createCharacteristic(
    TIGA_ACK_CHAR_UUID, BLECharacteristic::PROPERTY_WRITE | BLECharacteristic::PROPERTY_WRITE_NR);
  pAckChar->setCallbacks(new TIGAAckCallbacks());
  pService->start();

  BLEAdvertising* pAdv = BLEDevice::getAdvertising();
  pAdv->addServiceUUID(TIGA_SERVICE_UUID);
  pAdv->setScanResponse(true);
  pAdv->setMinPreferred(0x06);   // helps iPhone connections
  pAdv->setMaxPreferred(0x12);
  BLEDevice::startAdvertising();

  Serial.println("[BLE] Advertising as TIGA-1 (protocol v11)");
}

void bleNotify() {
  if (!bleConnected) return;

  uint8_t pkt[20] = {0};

  pkt[0] = (uint8_t)constrain((int)data.heartRate, 0, 255);
  pkt[1] = (uint8_t)constrain((int)data.spO2, 0, 100);
  pkt[2] = data.spO2Valid ? 1 : 0;

  uint16_t steps = (uint16_t)constrain(data.steps, 0, 65535);
  pkt[3] = steps & 0xFF;
  pkt[4] = (steps >> 8) & 0xFF;

  int16_t altX10 = (int16_t)constrain((int)(data.altitudeM * 10), -32768, 32767);
  pkt[5] = altX10 & 0xFF;
  pkt[6] = ((uint16_t)altX10 >> 8) & 0xFF;

  pkt[7]  = (uint8_t)constrain(data.floorsUp, 0, 255);
  pkt[8]  = (uint8_t)constrain((int)data.battery, 0, 100);
  pkt[9]  = data.wearing ? 1 : 0;
  pkt[10] = (uint8_t)constrain(daily.fallCount, 0, 255);
  pkt[11] = data.isStable ? 1 : 0;
  pkt[12] = gpsData.hasFix ? 1 : 0;
  pkt[13] = (uint8_t)constrain(gpsData.satellites, 0, 255);

  uint16_t presX10 = (uint16_t)constrain((int)(data.pressureHPa * 10), 0, 65535);
  pkt[14] = presX10 & 0xFF;
  pkt[15] = (presX10 >> 8) & 0xFF;

  pkt[16] = TIGA_PROTOCOL_VER;
  uint16_t taps = (uint16_t)constrain(piezoTapCount, 0, 65535);
  pkt[17] = taps & 0xFF;
  pkt[18] = (taps >> 8) & 0xFF;
  pkt[19] = (mpuOK ? 1 : 0) | (maxOK ? 2 : 0) | (bmpOK ? 4 : 0) |
            (piezoOK ? 8 : 0) | (logOK ? 16 : 0) |
            ((alertKind == ALERT_SOS)  ? 0x20 : 0) |
            ((alertKind == ALERT_FALL) ? 0x40 : 0) |
            (alertAcked ? 0x80 : 0);

  pDataChar->setValue(pkt, 20);
  pDataChar->notify();

  // Diagnostics packet
  bleSeq++;
  uint8_t dg[16] = {0};
  uint32_t seq = bleSeq;
  dg[0] = seq & 0xFF;
  dg[1] = (seq >> 8) & 0xFF;
  dg[2] = (seq >> 16) & 0xFF;
  dg[3] = (seq >> 24) & 0xFF;
  uint32_t heapKB = ESP.getFreeHeap() / 1024UL;
  uint32_t minKB  = minFreeHeap / 1024UL;
  if (heapKB > 65535UL) heapKB = 65535UL;
  if (minKB  > 65535UL) minKB  = 65535UL;
  dg[4]  = heapKB & 0xFF;
  dg[5]  = (heapKB >> 8) & 0xFF;
  dg[6]  = minKB & 0xFF;
  dg[7]  = (minKB >> 8) & 0xFF;
  dg[8]  = bootCount & 0xFF;
  dg[9]  = (bootCount >> 8) & 0xFF;
  dg[10] = sessionId & 0xFF;
  dg[11] = (sessionId >> 8) & 0xFF;
  dg[12] = stepCadence & 0xFF;
  dg[13] = (stepCadence >> 8) & 0xFF;
  pDiagChar->setValue(dg, 16);
  pDiagChar->notify();
}
