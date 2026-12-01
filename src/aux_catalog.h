#pragma once
// AUX-N funkció katalógus a joystick oldalán: katalógus-azonosító (aux_label_protocol.h, AUXL_CAT_*)
// -> ikon + jelvény (pl. "1") + rövid név. A gép csak a számot küldi, a rajz itt van.
// Új funkció: a protokoll fejlécben új AUXL_CAT_* szám, ide egy sor, ha kell, új MIcon.
#include <stdint.h>
#include "aux_label_protocol.h"
#include "muller_funcs.h"

struct AuxCatEntry {
  uint16_t    cat;
  MIcon       icon;
  const char* badge;   // kis szám / betű az ikon sarkában (nullptr = nincs)
  const char* hu;
  const char* en;
};

inline const AuxCatEntry* auxCatalog(uint16_t cat) {
  static const AuxCatEntry T[] = {
    {AUXL_CAT_MASTER,      MIcon::Power,      nullptr, "Be/ki",         "On/off"},
    {AUXL_CAT_RATE_PLUS,   MIcon::RatePlus,   nullptr, "Adag +",        "Rate +"},
    {AUXL_CAT_RATE_MINUS,  MIcon::RateMinus,  nullptr, "Adag -",        "Rate -"},
    {AUXL_CAT_RATE_100,    MIcon::Target100,  nullptr, "Adag 100%",     "Rate 100%"},
    {AUXL_CAT_SEC_AUTO,    MIcon::SecAuto,    nullptr, "Auto szakasz",  "Auto section"},
    {AUXL_CAT_LAMP1,       MIcon::Lamp,       "1",     "Lámpa 1",       "Light 1"},
    {AUXL_CAT_LAMP2,       MIcon::Lamp,       "2",     "Lámpa 2",       "Light 2"},
    {AUXL_CAT_ACK,         MIcon::Ack,        nullptr, "Nyugtázás",     "Acknowledge"},
    {AUXL_CAT_MANUAL_AUTO, MIcon::AutoManual, nullptr, "Kézi/auto",     "Manual/auto"},
    {AUXL_CAT_SPREAD,      MIcon::Spread,     nullptr, "Szórás",        "Spreading"},
    {AUXL_CAT_BORDER,      MIcon::Border,     nullptr, "Határszórás",   "Border"},
    {AUXL_CAT_METER1,      MIcon::Meter,      "1",     "Adagoló 1",     "Meter 1"},
    {AUXL_CAT_METER2,      MIcon::Meter,      "2",     "Adagoló 2",     "Meter 2"},
    {AUXL_CAT_CRANK,       MIcon::Crank,      nullptr, "Leforgatás",    "Calibrate"},
    {AUXL_CAT_MARKER,      MIcon::Marker,     nullptr, "Nyomjelző",     "Marker"},
    {AUXL_CAT_FAN_REV,     MIcon::FanRev,     nullptr, "Visszafúvás",   "Fan reverse"},
  };
  for (const auto& e : T)
    if (e.cat == cat) return &e;
  return nullptr;
}
