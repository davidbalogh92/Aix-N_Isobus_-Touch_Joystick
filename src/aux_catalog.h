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
  bool        bmpBadge;   // a jelvényt a bitmap fehér mezőjébe írjuk (permetező szakasz 1..16)
};
// Az eredeti ikonok a vetőgép V2 SVG-iből (ugyanaz, mint a VT-n). Ahol nincs (szóró, kézi/auto),
// a saját vektoros MIcon rajz megy.
#define AUXC_NB AUX_BMP_NONE

// A gép ikonkészlete szerinti ikon (AUXL_ICONSET_*, a címke jelzőinek felső bitjei): a közös funkciókat
// (1..49) több gép is küldi, mindegyik a saját VT-ikonjával. Ha a készletben nincs külön, a katalógusé marad.
struct AuxIconOverride { uint8_t set; uint16_t cat; uint8_t bmpOff, bmpOn; };
inline void auxIconFor(const struct AuxCatEntry& e, uint8_t set, uint8_t& bmpOff, uint8_t& bmpOn);

inline const AuxCatEntry* auxCatalog(uint16_t cat) {
  static const AuxCatEntry T[] = {
    {AUXL_CAT_MASTER,      MIcon::Power,      nullptr, "Be/ki",         "On/off",       VG_MASTER_OFF, VG_MASTER_ON, false},
    {AUXL_CAT_RATE_PLUS,   MIcon::RatePlus,   nullptr, "Adag +",        "Rate +",       VG_RATE_PLUS,  VG_RATE_PLUS, false},
    {AUXL_CAT_RATE_MINUS,  MIcon::RateMinus,  nullptr, "Adag -",        "Rate -",       VG_RATE_MINUS, VG_RATE_MINUS, false},
    {AUXL_CAT_RATE_100,    MIcon::Target100,  nullptr, "Adag 100%",     "Rate 100%",    VG_RATE_RESET, VG_RATE_RESET, false},
    {AUXL_CAT_SEC_AUTO,    MIcon::SecAuto,    nullptr, "Auto szakasz",  "Auto section", VG_TC_OFF,     VG_TC_ON, false},
    {AUXL_CAT_LAMP1,       MIcon::Lamp,       "1",     "Lámpa 1",       "Light 1",      VG_LAMP1_OFF,  VG_LAMP1_ON, false},
    {AUXL_CAT_LAMP2,       MIcon::Lamp,       "2",     "Lámpa 2",       "Light 2",      VG_LAMP2_OFF,  VG_LAMP2_ON, false},
    {AUXL_CAT_ACK,         MIcon::Ack,        nullptr, "Nyugtázás",     "Acknowledge",  VG_ACK,        VG_ACK, false},
    {AUXL_CAT_MANUAL_AUTO, MIcon::AutoManual, nullptr, "Kézi/auto",     "Manual/auto",  PS_MODE_MANUAL, PS_MODE_AUTO, false},
    {AUXL_CAT_SPREAD,      MIcon::Spread,     nullptr, "Szórás",        "Spreading",    AUXC_NB,            AUXC_NB, false},
    {AUXL_CAT_BORDER,      MIcon::Border,     nullptr, "Határszórás",   "Border",       AUXC_NB,            AUXC_NB, false},
    {AUXL_CAT_METER1,      MIcon::Meter,      "1",     "Adagoló 1",     "Meter 1",      VG_METER1_OFF, VG_METER1_ON, false},
    {AUXL_CAT_METER2,      MIcon::Meter,      "2",     "Adagoló 2",     "Meter 2",      VG_METER2_OFF, VG_METER2_ON, false},
    {AUXL_CAT_CRANK,       MIcon::Crank,      nullptr, "Leforgatás",    "Calibrate",    VG_CRANK,      VG_CRANK, false},
    {AUXL_CAT_MARKER,      MIcon::Marker,     nullptr, "Szétnyit/jelző", "Fold/marker", VG_FOLD,       VG_MARKER, false},
    {AUXL_CAT_FAN_REV,     MIcon::FanRev,     nullptr, "Visszafúvás",   "Fan reverse",  VG_COOLER_REV, VG_COOLER_REV_ON, false},
    // permetező (Isobus_Esp_Sprayer)
    {AUXL_CAT_SEC_L_CLOSE, MIcon::SectOffLR,  nullptr, "Zár balról",    "Close left",   PS_L_CLOSE,    PS_L_CLOSE, false},
    {AUXL_CAT_SEC_L_OPEN,  MIcon::SectOnRL,   nullptr, "Nyit balról",   "Open left",    PS_L_OPEN,     PS_L_OPEN, false},
    {AUXL_CAT_SEC_R_OPEN,  MIcon::SectOnLR,   nullptr, "Nyit jobbról",  "Open right",   PS_R_OPEN,     PS_R_OPEN, false},
    {AUXL_CAT_SEC_R_CLOSE, MIcon::SectOffRL,  nullptr, "Zár jobbról",   "Close right",  PS_R_CLOSE,    PS_R_CLOSE, false},
    {AUXL_CAT_SEC_ALL,     MIcon::SectMain,   nullptr, "Minden szakasz", "All sections", PS_SEC_ALL,   PS_SEC_ALL, false},
    {AUXL_CAT_EDGE_L,      MIcon::SectMain,   "B",     "Bal szél",      "Left edge",    PS_EDGE_L_OFF, PS_EDGE_L_ON, false},
    {AUXL_CAT_EDGE_R,      MIcon::SectMain,   "J",     "Jobb szél",     "Right edge",   PS_EDGE_R_OFF, PS_EDGE_R_ON, false},
    {AUXL_CAT_NOZ_AUTO,    MIcon::AutoManual, nullptr, "Fúvóka auto",   "Nozzle auto",  PS_NOZ_AUTO,   PS_NOZ_AUTO, false},
    {AUXL_CAT_DROP_PLUS,   MIcon::RatePlus,   nullptr, "Csepp +",       "Droplet +",    PS_DROP_PLUS,  PS_DROP_PLUS, false},
    {AUXL_CAT_DROP_MINUS,  MIcon::RateMinus,  nullptr, "Csepp -",       "Droplet -",    PS_DROP_MINUS, PS_DROP_MINUS, false},
#define AUXC_SEC(n) {AUXL_CAT_SECTION1 + (n) - 1, MIcon::SectMain, #n, "Szakasz " #n, "Section " #n, PS_SEC, PS_SEC, true}
    AUXC_SEC(1), AUXC_SEC(2), AUXC_SEC(3), AUXC_SEC(4), AUXC_SEC(5), AUXC_SEC(6), AUXC_SEC(7), AUXC_SEC(8),
    AUXC_SEC(9), AUXC_SEC(10), AUXC_SEC(11), AUXC_SEC(12), AUXC_SEC(13), AUXC_SEC(14), AUXC_SEC(15), AUXC_SEC(16),
#undef AUXC_SEC
    // hidraulika (permetező hidraulikamodul), nyomva tartásos
    {AUXL_CAT_HYD_LIFT_UP,       MIcon::BoomUp,      nullptr, "Emelés",       "Raise",        HY_LIFT_UP,       HY_LIFT_UP, false},
    {AUXL_CAT_HYD_LIFT_DOWN,     MIcon::BoomDown,    nullptr, "Süllyesztés",  "Lower",        HY_LIFT_DOWN,     HY_LIFT_DOWN, false},
    {AUXL_CAT_HYD_TILT_LEFT,     MIcon::TiltLeftUp,  nullptr, "Dönt balra",   "Tilt left",    HY_TILT_LEFT,     HY_TILT_LEFT, false},
    {AUXL_CAT_HYD_TILT_RIGHT,    MIcon::TiltRightUp, nullptr, "Dönt jobbra",  "Tilt right",   HY_TILT_RIGHT,    HY_TILT_RIGHT, false},
    {AUXL_CAT_HYD_WINGL_UP,      MIcon::TiltLeftUp,  nullptr, "Bal szárny fel", "Left wing up", HY_WINGL_UP,    HY_WINGL_UP, false},
    {AUXL_CAT_HYD_WINGL_DOWN,    MIcon::TiltLeftUp,  nullptr, "Bal szárny le", "Left wing down", HY_WINGL_DOWN, HY_WINGL_DOWN, false},
    {AUXL_CAT_HYD_WINGR_UP,      MIcon::TiltRightUp, nullptr, "Jobb szárny fel", "Right wing up", HY_WINGR_UP,  HY_WINGR_UP, false},
    {AUXL_CAT_HYD_WINGR_DOWN,    MIcon::TiltRightUp, nullptr, "Jobb szárny le", "Right wing down", HY_WINGR_DOWN, HY_WINGR_DOWN, false},
    {AUXL_CAT_HYD_LOCK,          MIcon::AxleLock,    nullptr, "Reteszel",     "Lock",         HY_LOCK_LOCK,     HY_LOCK_LOCK, false},
    {AUXL_CAT_HYD_UNLOCK,        MIcon::AxleLock,    nullptr, "Kiold",        "Unlock",       HY_LOCK_UNLOCK,   HY_LOCK_UNLOCK, false},
    {AUXL_CAT_HYD_DRAWBAR_LEFT,  MIcon::SteerLeft,   nullptr, "Vonórúd bal",  "Drawbar left", HY_DRAWBAR_LEFT,  HY_DRAWBAR_LEFT, false},
    {AUXL_CAT_HYD_DRAWBAR_RIGHT, MIcon::SteerRight,  nullptr, "Vonórúd jobb", "Drawbar right", HY_DRAWBAR_RIGHT, HY_DRAWBAR_RIGHT, false},
    {AUXL_CAT_HYD_AUX1_A,        MIcon::Marker,      "1",     "Segéd 1 A",    "Aux 1 A",      HY_AUX1_A,        HY_AUX1_A, false},
    {AUXL_CAT_HYD_AUX1_B,        MIcon::Marker,      "1",     "Segéd 1 B",    "Aux 1 B",      HY_AUX1_B,        HY_AUX1_B, false},
    {AUXL_CAT_HYD_AUX2_A,        MIcon::Marker,      "2",     "Segéd 2 A",    "Aux 2 A",      HY_AUX2_A,        HY_AUX2_A, false},
    {AUXL_CAT_HYD_AUX2_B,        MIcon::Marker,      "2",     "Segéd 2 B",    "Aux 2 B",      HY_AUX2_B,        HY_AUX2_B, false},
    {AUXL_CAT_HYD_FOLD1_OPEN,    MIcon::FoldOut,     "1",     "Nyit 1",       "Unfold 1",     HY_FOLDN_1_OPEN,  HY_FOLDN_1_OPEN, false},
    {AUXL_CAT_HYD_FOLD1_CLOSE,   MIcon::FoldIn,      "1",     "Csuk 1",       "Fold 1",       HY_FOLDN_1_CLOSE, HY_FOLDN_1_CLOSE, false},
    {AUXL_CAT_HYD_FOLD2_OPEN,    MIcon::FoldOut,     "2",     "Nyit 2",       "Unfold 2",     HY_FOLDN_2_OPEN,  HY_FOLDN_2_OPEN, false},
    {AUXL_CAT_HYD_FOLD2_CLOSE,   MIcon::FoldIn,      "2",     "Csuk 2",       "Fold 2",       HY_FOLDN_2_CLOSE, HY_FOLDN_2_CLOSE, false},
    {AUXL_CAT_HYD_FOLD3_OPEN,    MIcon::FoldOut,     "3",     "Nyit 3",       "Unfold 3",     HY_FOLDN_3_OPEN,  HY_FOLDN_3_OPEN, false},
    {AUXL_CAT_HYD_FOLD3_CLOSE,   MIcon::FoldIn,      "3",     "Csuk 3",       "Fold 3",       HY_FOLDN_3_CLOSE, HY_FOLDN_3_CLOSE, false},
    {AUXL_CAT_HYD_FOLD4_OPEN,    MIcon::FoldOut,     "4",     "Nyit 4",       "Unfold 4",     HY_FOLDN_4_OPEN,  HY_FOLDN_4_OPEN, false},
    {AUXL_CAT_HYD_FOLD4_CLOSE,   MIcon::FoldIn,      "4",     "Csuk 4",       "Fold 4",       HY_FOLDN_4_CLOSE, HY_FOLDN_4_CLOSE, false},
    {AUXL_CAT_HYD_FOLD_OPEN,     MIcon::FoldOut,     nullptr, "Keret nyit",   "Boom unfold",  HY_FOLD_ALL_OPEN, HY_FOLD_ALL_OPEN, false},
    {AUXL_CAT_HYD_FOLD_CLOSE,    MIcon::FoldIn,      nullptr, "Keret csuk",   "Boom fold",    HY_FOLD_ALL_CLOSE, HY_FOLD_ALL_CLOSE, false},
  };
  for (const auto& e : T)
    if (e.cat == cat) return &e;
  return nullptr;
}
#undef AUXC_NB

inline void auxIconFor(const AuxCatEntry& e, uint8_t set, uint8_t& bmpOff, uint8_t& bmpOn) {
  static const AuxIconOverride T[] = {
    {AUXL_ICONSET_SPRAYER, AUXL_CAT_MASTER,     PS_MASTER_OFF, PS_MASTER_ON},
    {AUXL_ICONSET_SPRAYER, AUXL_CAT_RATE_PLUS,  PS_RATE_PLUS,  PS_RATE_PLUS},
    {AUXL_ICONSET_SPRAYER, AUXL_CAT_RATE_MINUS, PS_RATE_MINUS, PS_RATE_MINUS},
    {AUXL_ICONSET_SPRAYER, AUXL_CAT_RATE_100,   PS_RATE_RESET, PS_RATE_RESET},
    {AUXL_ICONSET_SPRAYER, AUXL_CAT_SEC_AUTO,   PS_SEC_AUTO,   PS_SEC_AUTO},
    {AUXL_ICONSET_SPRAYER, AUXL_CAT_LAMP1,      PS_LIGHT_OFF,  PS_LIGHT_ON},
    {AUXL_ICONSET_SPRAYER, AUXL_CAT_ACK,        PS_ACK,        PS_ACK},
  };
  bmpOff = e.bmpOff;
  bmpOn = e.bmpOn;
  if (set == AUXL_ICONSET_DEFAULT) return;
  for (const auto& o : T)
    if (o.set == set && o.cat == e.cat) {
      bmpOff = o.bmpOff;
      bmpOn = o.bmpOn;
      return;
    }
}
