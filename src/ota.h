#pragma once
// WiFi OTA frissítés: saját hozzáférési pont (csak a Frissítés képernyőn), böngészős feltöltő oldal.
// A WiFi alapból KI van kapcsolva; otaStart() kapcsolja be, otaStop() ki.
// Csak alkalmazás képet fogad (..._APP_OTA.bin, első bájt 0xE9); a ..._FULL_0x0.bin-t elutasítja.
#include <Arduino.h>

enum class OtaState : uint8_t { Off, Ready, Receiving, Done, Error };

struct OtaStatus {
  OtaState state = OtaState::Off;
  uint32_t received = 0;     // eddig fogadott bájt
  uint32_t total = 0;        // a fájl mérete (ha a böngésző megadta), 0 = ismeretlen
  uint8_t  clients = 0;      // csatlakozott eszközök
  uint16_t joins = 0;        // sikeres WiFi csatlakozások (jelszó elfogadva)
  uint16_t leaves = 0;       // lecsatlakozások
  bool     open = false;     // nyílt hálózat (jelszó nélkül)
  uint8_t  netMode = 1;      // 0 WPA2, 1 WPA/WPA2 kompatibilis (PMF nélkül), 2 nyílt
  uint8_t  powerIdx = 1;     // adóteljesítmény: 0 = 5, 1 = 11, 2 = 19,5 dBm
  uint32_t lastActivityMs = 0;
  char     ssid[24] = "";
  char     pass[16] = "";
  char     msg[64] = "";     // hibaüzenet / fájlnév
};

void otaStart(uint8_t netMode = 1, uint8_t powerIdx = 1);
void otaStop();
void otaSetNet(uint8_t netMode, uint8_t powerIdx);   // hálózat / adás váltás, a webszerver fut tovább
const char* otaNetText(uint8_t m, bool hu);
const char* otaPowerText(uint8_t i);
void otaLoop();                 // a Frissítés képernyő ciklusából
const OtaStatus& otaStatus();
