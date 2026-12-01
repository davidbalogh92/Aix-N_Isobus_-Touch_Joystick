#pragma once
// AUX-N funkció katalógus a joystick oldalán: katalógus-azonosító (aux_label_protocol.h, AUXL_CAT_*)
// -> ikon + jelvény (pl. "1") + rövid név. A gép csak a számot küldi, a rajz itt van.
// Új funkció: a protokoll fejlécben új AUXL_CAT_* szám, ide egy sor, ha kell, új MIcon.
#include <stdint.h>
#include "aux_label_protocol.h"
#include "muller_funcs.h"
#include "aux_icons_gen.h"

struct AuxCatEntry {
  uint16_t    cat;
  MIcon       icon;
  const char* badge;   // kis szám / betű az ikon sarkában (nullptr = nincs)
  const char* hu;
  const char* en;
  uint8_t     bmpOff;  // a gép eredeti ikonja (aux_icons_gen.h): KI / nem kapcsoló állapot
  uint8_t     bmpOn;   // BE állapot (ha nincs külön: ugyanaz)
};
// Az eredeti ikonok a vetőgép V2 SVG-iből (ugyanaz, mint a VT-n). Ahol nincs (szóró, kézi/auto),
// a saját vektoros MIcon rajz megy.
#define AUXC_NB AUX_BMP_NONE

inline const AuxCatEntry* auxCatalog(uint16_t cat) {
  static const AuxCatEntry T[] = {
    {AUXL_CAT_MASTER,      MIcon::Power,      nullptr, "Be/ki",         "On/off",       VG_MASTER_OFF, VG_MASTER_ON},
    {AUXL_CAT_RATE_PLUS,   MIcon::RatePlus,   nullptr, "Adag +",        "Rate +",       VG_RATE_PLUS,  VG_RATE_PLUS},
    {AUXL_CAT_RATE_MINUS,  MIcon::RateMinus,  nullptr, "Adag -",        "Rate -",       VG_RATE_MINUS, VG_RATE_MINUS},
    {AUXL_CAT_RATE_100,    MIcon::Target100,  nullptr, "Adag 100%",     "Rate 100%",    VG_RATE_RESET, VG_RATE_RESET},
    {AUXL_CAT_SEC_AUTO,    MIcon::SecAuto,    nullptr, "Auto szakasz",  "Auto section", VG_TC_OFF,     VG_TC_ON},
    {AUXL_CAT_LAMP1,       MIcon::Lamp,       "1",     "Lámpa 1",       "Light 1",      VG_LAMP1_OFF,  VG_LAMP1_ON},
    {AUXL_CAT_LAMP2,       MIcon::Lamp,       "2",     "Lámpa 2",       "Light 2",      VG_LAMP2_OFF,  VG_LAMP2_ON},
    {AUXL_CAT_ACK,         MIcon::Ack,        nullptr, "Nyugtázás",     "Acknowledge",  VG_ACK,        VG_ACK},
    {AUXL_CAT_MANUAL_AUTO, MIcon::AutoManual, nullptr, "Kézi/auto",     "Manual/auto",  AUXC_NB,            AUXC_NB},
    {AUXL_CAT_SPREAD,      MIcon::Spread,     nullptr, "Szórás",        "Spreading",    AUXC_NB,            AUXC_NB},
    {AUXL_CAT_BORDER,      MIcon::Border,     nullptr, "Határszórás",   "Border",       AUXC_NB,            AUXC_NB},
    {AUXL_CAT_METER1,      MIcon::Meter,      "1",     "Adagoló 1",     "Meter 1",      VG_METER1_OFF, VG_METER1_ON},
    {AUXL_CAT_METER2,      MIcon::Meter,      "2",     "Adagoló 2",     "Meter 2",      VG_METER2_OFF, VG_METER2_ON},
    {AUXL_CAT_CRANK,       MIcon::Crank,      nullptr, "Leforgatás",    "Calibrate",    VG_CRANK,      VG_CRANK},
    {AUXL_CAT_MARKER,      MIcon::Marker,     nullptr, "Szétnyit/jelző", "Fold/marker", VG_FOLD,       VG_MARKER},
    {AUXL_CAT_FAN_REV,     MIcon::FanRev,     nullptr, "Visszafúvás",   "Fan reverse",  VG_COOLER_REV, VG_COOLER_REV_ON},
  };
  for (const auto& e : T)
    if (e.cat == cat) return &e;
  return nullptr;
}
#undef AUXC_NB
