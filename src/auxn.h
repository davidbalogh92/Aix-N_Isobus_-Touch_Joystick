#pragma once
// AUX-N (ISO 11783-6, Auxiliary Control Type 2) bemeneti eszköz az AgIsoStack++ könyvtárral.
// - címfoglalás (NAME: IG 2, funkció 129, saját identity a MAC-ből)
// - VT bejelentkezés, object pool feltöltés (src/auxn_pool.h: 8 db Aux Input Type 2, B1..B8)
// - a gombok állapotát (0 felengedve / 1 lenyomva / 2 tartva) küldi a VT által engedélyezett bemenetekre
// A TWAI drivert a can_monitor kezeli (egyetlen tulajdonos); ez a modul egy saját AgIsoStack
// "plugin"-en keresztül kapja a frame-eket (auxnHandleFrame) és a canSend()-del küld (2 ms szünettel).
#include <Arduino.h>

enum class AuxnState : uint8_t {
  Off,         // nem fut (nem AUX-N mód)
  Claiming,    // címfoglalás
  WaitVt,      // vár a terminálra (VT Status)
  Connecting,  // bejelentkezés (memória, soft key, font, hardver lekérdezés, verzió)
  Uploading,   // object pool feltöltés
  Connected,   // bejelentkezve, a bemenetek élnek
  Failed,      // a VT elutasította (pl. kevés memória) - újrapróbálja
};

struct AuxnStatus {
  AuxnState state   = AuxnState::Off;
  uint8_t  addr     = 0xFE;   // saját cím
  uint8_t  vtAddr   = 0xFE;   // a VT címe
  uint8_t  enabled  = 0;      // bitmaszk: a VT által engedélyezett (hozzárendelt) bemenetek, B1 = bit0
  bool     learn    = false;  // a VT tanuló (hozzárendelő) módban van
  uint8_t  vtVer    = 0;      // VT verzió (3, 4, 5, 6), 0 = ismeretlen
};

// Funkció címke a géptől (aux_label_protocol.h, PGN 0xFFA5): mi van az adott gombon
struct AuxnLabel {
  bool     valid  = false;
  uint16_t cat    = 0;      // AUXL_CAT_* (ikon + név: aux_catalog.h)
  uint8_t  flags  = 0;      // AUXL_FLAG_*
  uint8_t  state  = 0xFF;   // AUXL_STATE_* (kapcsolónál be/ki)
  uint8_t  src    = 0xFE;   // a küldő gép címe
  uint32_t lastMs = 0;
};

void auxnBegin();                                              // csak AUX-N módban hívd (setup)
void auxnHandleFrame(uint32_t id, const uint8_t* d, uint8_t len); // a can_monitor RX hookjából
void auxnUpdate();                                             // minden ciklusban (minden képernyőn!)
void auxnSetKey(int8_t k);                                     // aktív gomb: 0..7, -1 = mind felengedve
const AuxnStatus& auxnStatus();
const AuxnLabel& auxnLabel(uint8_t i);                         // B1 = 0
uint32_t auxnLabelsVersion();                                  // minden címke változáskor nő (újrarajzoláshoz)
const char* auxnStateText(AuxnState s, bool hu);
