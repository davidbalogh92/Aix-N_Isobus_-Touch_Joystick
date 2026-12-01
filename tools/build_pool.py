#!/usr/bin/env python3
"""AUX-N object pool generátor -> src/auxn_pool.h (C tömb).

Futtatás: python3 tools/build_pool.py   (a CI is futtatja, a generált fájl a repóban is benne van)

A pool szándékosan kicsi és VT3-biztos (a Müller terminál VT3-as, a referencia:
davidbalogh92/AgIsoAuxInputs build_aux_pool.py, ugyanezekkel a formátumokkal):
  - Working Set (0) + WS jelölő ("JOY")
  - egy 200x200-as adatmaszk (minden VT-n elfér): cím, súgó, B1..B8 élő állapot mezők, kredit, verzió
  - 8 db Auxiliary Input Type 2 (200..207, ÁLLANDÓ azonosítók!), jelölők "B1".."B8" (400..407)
Az Output String justify mezőjében csak vízszintes bitek vannak (a függőleges bitek a VT3-at elrontják).
"""
import pathlib
import re
import struct

ROOT = pathlib.Path(__file__).resolve().parent.parent
OUT = ROOT / "src" / "auxn_pool.h"

NULL_ID = 0xFFFF
# objektum típusok
T_WS, T_DATA_MASK, T_OUT_STRING, T_FONT, T_AUX_IN2 = 0, 1, 11, 23, 32
# színek (VT alap paletta)
BLACK, WHITE, GREEN, SILVER, GREY, YELLOW = 0, 1, 2, 7, 8, 14
# font méret enum: 0=6x8, 2=8x12, 3=12x16, 4=16x16
F6X8, F8X12, F12X16, F16X16 = 0, 2, 3, 4
FONT_PX = {F6X8: (6, 8), F8X12: (8, 12), F12X16: (12, 16), F16X16: (16, 16)}
JUSTIFY_LEFT, JUSTIFY_CENTER = 0, 1
FUNC_BOOLEAN_MOMENTARY = 2

# azonosítók - a 8 AUX bemenet és jelölőik azonosítója SOHA ne változzon (hozzárendelések!)
WORKING_SET = 0
WS_DESIGNATOR = 1
MAIN_MASK = 1000
FONT_TITLE = 2001     # 8x12 fehér
FONT_SMALL = 2002     # 6x8 ezüst
FONT_DESIG = 2003     # 16x16 fekete
FONT_TEXT = 2004      # 6x8 fehér
FONT_BOX = 2005       # 12x16 fekete (állapot mezők)
STATE_BASE = 1200     # 1200..1207: B1..B8 élő állapot mező (háttérszín futás közben változik)
BOX_W, BOX_H = 46, 34
STR_TITLE, STR_CREDIT, STR_VERSION, STR_HELP1, STR_HELP2 = 1100, 1101, 1102, 1103, 1104
AUX_BASE = 200        # 200..207
DESIG_BASE = 400      # 400..407
NUM_INPUTS = 8

# jelölő doboz a 60x32-es (széles) soft key területen belül: (x, y, w, h)
DESIG_BOX = (0, 6, 60, 20)


class Obj:
    def __init__(self, oid, otype):
        self.b = bytearray(struct.pack("<HB", oid, otype))

    def u8(self, v):
        self.b += struct.pack("<B", v & 0xFF)
        return self

    def u16(self, v):
        self.b += struct.pack("<H", v & 0xFFFF)
        return self

    def i16(self, v):
        self.b += struct.pack("<h", v)
        return self

    def raw(self, data):
        self.b += data
        return self


def fits(text, font, w, h, what):
    fw, fh = FONT_PX[font]
    assert len(text) * fw <= w and fh <= h, f"{what}: {text!r} nem fér el {w}x{h}-ben"


def font_attr(oid, colour, size):
    # colour, size, type (0 = ISO 8859-1), style, nMacros
    return Obj(oid, T_FONT).u8(colour).u8(size).u8(0).u8(0).u8(0)


def out_string(oid, w, h, bg, font_id, font_size, text, justify=JUSTIFY_LEFT, transparent=True):
    fits(text, font_size, w, h, f"string {oid}")
    o = Obj(oid, T_OUT_STRING).u16(w).u16(h).u8(bg).u16(font_id)
    o.u8(1 if transparent else 0)        # options: bit0 átlátszó
    o.u16(NULL_ID)                       # nincs string változó
    o.u8(justify & 0x03)                 # csak vízszintes igazítás (VT3)
    o.u16(len(text)).raw(text)
    o.u8(0)                              # makrók
    return o


def main():
    src = (ROOT / "src" / "config.h").read_text(encoding="utf-8")
    ver = re.search(r'FW_VERSION\s+"([^"]+)"', src).group(1)

    objs = []
    # Working Set: bg, selectable, active mask, nChildren, nMacros, nLang, gyerek (id, x, y)
    ws = Obj(WORKING_SET, T_WS).u8(WHITE).u8(1).u16(MAIN_MASK).u8(1).u8(0).u8(0)
    ws.u16(WS_DESIGNATOR).i16(DESIG_BOX[0]).i16(DESIG_BOX[1])
    objs.append(ws)
    objs.append(out_string(WS_DESIGNATOR, DESIG_BOX[2], DESIG_BOX[3], WHITE, FONT_DESIG, F16X16, b"JOY",
                           JUSTIFY_CENTER, transparent=False))

    # adatmaszk 200x200 (a legkisebb megengedett VT maszkméret, mindenhol elfér)
    title = b"AUX-N Touch Joystick"
    credit = "Balogh Dávid & Claude".encode("latin-1")
    version = f"Firmware v{ver}".encode("latin-1")
    help1 = b"B1..B8: assign in AUX-N menu"
    help2 = b"green=assigned yellow=pressed"
    children = [
        (STR_TITLE, 4, 8),
        (STR_HELP1, 4, 30),
        (STR_HELP2, 4, 42),
    ]
    # 4 x 2 állapot mező: szürke = nincs hozzárendelve, zöld = hozzárendelve, sárga = lenyomva
    for i in range(NUM_INPUTS):
        children.append((STATE_BASE + i, 4 + (i % 4) * (BOX_W + 3), 62 + (i // 4) * (BOX_H + 8)))
    children += [
        (STR_CREDIT, 4, 170),
        (STR_VERSION, 4, 184),
    ]
    dm = Obj(MAIN_MASK, T_DATA_MASK).u8(BLACK).u16(NULL_ID).u8(len(children)).u8(0)
    for cid, x, y in children:
        dm.u16(cid).i16(x).i16(y)
    objs.append(dm)
    objs.append(font_attr(FONT_TITLE, WHITE, F8X12))
    objs.append(font_attr(FONT_SMALL, SILVER, F6X8))
    objs.append(font_attr(FONT_DESIG, BLACK, F16X16))
    objs.append(font_attr(FONT_TEXT, WHITE, F6X8))
    objs.append(font_attr(FONT_BOX, BLACK, F12X16))
    objs.append(out_string(STR_TITLE, 192, 14, BLACK, FONT_TITLE, F8X12, title))
    objs.append(out_string(STR_HELP1, 192, 10, BLACK, FONT_TEXT, F6X8, help1))
    objs.append(out_string(STR_HELP2, 192, 10, BLACK, FONT_TEXT, F6X8, help2))
    objs.append(out_string(STR_CREDIT, 192, 10, BLACK, FONT_SMALL, F6X8, credit))
    objs.append(out_string(STR_VERSION, 192, 10, BLACK, FONT_SMALL, F6X8, version))
    for i in range(NUM_INPUTS):
        objs.append(out_string(STATE_BASE + i, BOX_W, BOX_H, GREY, FONT_BOX, F12X16, f"B{i + 1}".encode(),
                               JUSTIFY_CENTER, transparent=False))

    # 8 AUX bemenet (Boolean, momentary) + jelölők
    for i in range(NUM_INPUTS):
        aux = Obj(AUX_BASE + i, T_AUX_IN2).u8(WHITE).u8(FUNC_BOOLEAN_MOMENTARY & 0x1F).u8(1)
        aux.u16(DESIG_BASE + i).i16(DESIG_BOX[0]).i16(DESIG_BOX[1])
        objs.append(aux)
        objs.append(out_string(DESIG_BASE + i, DESIG_BOX[2], DESIG_BOX[3], WHITE, FONT_DESIG, F16X16,
                               f"B{i + 1}".encode(), JUSTIFY_CENTER, transparent=False))

    pool = b"".join(bytes(o.b) for o in objs)
    lines = []
    for i in range(0, len(pool), 16):
        lines.append("  " + ", ".join(f"0x{b:02X}" for b in pool[i:i + 16]) + ",")
    out = [
        "// GENERÁLT FÁJL - ne szerkeszd kézzel! (python3 tools/build_pool.py)",
        "// AUX-N object pool: Working Set, 200x200 adatmaszk, 8 db Aux Input Type 2 (B1..B8)",
        "#pragma once",
        "#include <stdint.h>",
        "",
        f"#define AUXN_POOL_FW \"{ver}\"",
        f"#define AUXN_AUX_BASE {AUX_BASE}      // B1..B8 = {AUX_BASE}..{AUX_BASE + NUM_INPUTS - 1} (állandó!)",
        f"#define AUXN_NUM_INPUTS {NUM_INPUTS}",
        f"#define AUXN_STATE_BASE {STATE_BASE}   // B1..B8 élő állapot mezők a VT maszkon (háttérszín)",
        f"#define AUXN_COL_IDLE {GREY}       // nincs hozzárendelve",
        f"#define AUXN_COL_ASSIGNED {GREEN}   // hozzárendelve (a VT engedélyezte)",
        f"#define AUXN_COL_PRESSED {YELLOW}   // lenyomva / tartva",
        "",
        f"static const uint8_t AUXN_POOL[{len(pool)}] = {{",
        *lines,
        "};",
        "",
    ]
    OUT.write_text("\n".join(out), encoding="utf-8")
    print(f"{OUT.relative_to(ROOT)}: {len(pool)} bájt, v{ver}")


if __name__ == "__main__":
    main()
