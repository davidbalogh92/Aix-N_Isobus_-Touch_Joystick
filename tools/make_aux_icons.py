#!/usr/bin/env python3
"""A gépek eredeti AUX ikonjai (SVG) -> src/aux_icons_gen.h (RLE tömörített RGB565 + alfa).

Futtatás: python3 tools/make_aux_icons.py   (a generált fájl a repóban van, a CI nem futtatja)

Forrás: assets/aux_icons/<gép>/*.svg - a gépvezérlő repójából változatlanul átmásolva (vetőgép V2:
assets/icons/softkeys/), és ugyanazzal a rajzolóval (tools/svgr.py) renderelve, így a joystick gombján
pontosan az az ikon látszik, mint a terminálon.

Tárolás: az RLE adat még egyszer DEFLATE-tel tömörítve (nyers, zlib fejléc nélkül, veszteségmentes – a
joystick src/aux_inflate.h-val bontja ki), mellette a kibontott hossz és a CRC32 (a natív teszt ezzel
ellenőrzi, hogy bájtra ugyanaz jön ki). Kb. harmadakkora, mint a puszta RLE.

RLE formátum (soronként folytonos, bal felülről):
  b & 0x80:  átlátszó futam, hossz = (b & 0x7F) + 1
  különben:  hossz = b + 1, utána alfa (0..255) és RGB565 (little endian) - azonos képpontok futama
"""
import pathlib
import sys
import zlib

ROOT = pathlib.Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
from svgr import render  # noqa: E402

SIZE = 72
OUT = ROOT / "src" / "aux_icons_gen.h"
ICONS = [  # (C név, fájl)
    ("VG_MASTER_ON", "vetogep/softkey_master_on"), ("VG_MASTER_OFF", "vetogep/softkey_master_off"),
    ("VG_METER1_ON", "vetogep/softkey_meter1_on"), ("VG_METER1_OFF", "vetogep/softkey_meter1_off"),
    ("VG_METER2_ON", "vetogep/softkey_meter2_on"), ("VG_METER2_OFF", "vetogep/softkey_meter2_off"),
    ("VG_TC_ON", "vetogep/softkey_tc_on"), ("VG_TC_OFF", "vetogep/softkey_tc_off"),
    ("VG_RATE_PLUS", "vetogep/softkey_rate_plus"), ("VG_RATE_MINUS", "vetogep/softkey_rate_minus"),
    ("VG_RATE_RESET", "vetogep/softkey_rate_reset"), ("VG_CRANK", "vetogep/softkey_crank"),
    ("VG_LAMP1_ON", "vetogep/softkey_lamp1_on"), ("VG_LAMP1_OFF", "vetogep/softkey_lamp1_off"),
    ("VG_LAMP2_ON", "vetogep/softkey_lamp2_on"), ("VG_LAMP2_OFF", "vetogep/softkey_lamp2_off"),
    ("VG_FOLD", "vetogep/softkey_fold"), ("VG_MARKER", "vetogep/softkey_marker"),
    ("VG_COOLER_REV", "vetogep/softkey_cooler_rev"), ("VG_COOLER_REV_ON", "vetogep/softkey_cooler_rev_on"),
    ("VG_ACK", "vetogep/softkey_ack"),
    # permetező (Isobus_Esp_Sprayer: assets/svg/softkeys/, assets/svg/hydro/)
    ("PS_L_CLOSE", "permetezo/softkey_l_close"), ("PS_L_OPEN", "permetezo/softkey_l_open"),
    ("PS_R_OPEN", "permetezo/softkey_r_open"), ("PS_R_CLOSE", "permetezo/softkey_r_close"),
    ("PS_SEC_ALL", "permetezo/softkey_sec_all"), ("PS_SEC", "permetezo/softkey_sec_blank"),
    ("PS_EDGE_L_ON", "permetezo/softkey_edge_l_on"), ("PS_EDGE_L_OFF", "permetezo/softkey_edge_l_off"),
    ("PS_EDGE_R_ON", "permetezo/softkey_edge_r_on"), ("PS_EDGE_R_OFF", "permetezo/softkey_edge_r_off"),
    ("PS_NOZ_AUTO", "permetezo/softkey_noz_auto"),
    ("PS_DROP_PLUS", "permetezo/softkey_drop_plus"), ("PS_DROP_MINUS", "permetezo/softkey_drop_minus"),
    ("PS_MODE_AUTO", "permetezo/softkey_mode_auto"), ("PS_MODE_MANUAL", "permetezo/softkey_mode_manual"),
    # a közös funkciók permetezős ikonjai (AUXL_ICONSET_SPRAYER)
    ("PS_MASTER_ON", "permetezo/softkey_master_on"), ("PS_MASTER_OFF", "permetezo/softkey_master_off"),
    ("PS_RATE_PLUS", "permetezo/softkey_rate_plus"), ("PS_RATE_MINUS", "permetezo/softkey_rate_minus"),
    ("PS_RATE_RESET", "permetezo/softkey_rate_reset"), ("PS_SEC_AUTO", "permetezo/softkey_sec_auto"),
    ("PS_LIGHT_ON", "permetezo/softkey_light_on"), ("PS_LIGHT_OFF", "permetezo/softkey_light_off"),
    ("PS_ACK", "permetezo/softkey_ack"),
] + [(f"HY_{n.upper()}", f"permetezo/hydro/{n}") for n in (
    "lift_up", "lift_down", "tilt_left", "tilt_right", "wingl_up", "wingl_down", "wingr_up", "wingr_down",
    "lock_lock", "lock_unlock", "drawbar_left", "drawbar_right", "aux1_a", "aux1_b", "aux2_a", "aux2_b",
    "foldn_1_open", "foldn_1_close", "foldn_2_open", "foldn_2_close", "foldn_3_open", "foldn_3_close",
    "foldn_4_open", "foldn_4_close", "fold_all_open", "fold_all_close")]


def rgb565(r, g, b):
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)


def encode(img):
    raw = img.tobytes()
    px = [tuple(raw[k:k + 4]) for k in range(0, len(raw), 4)]
    toks = []
    i = 0
    while i < len(px):
        r, g, b, a = px[i]
        if a < 8:
            n = 1
            while i + n < len(px) and px[i + n][3] < 8 and n < 128:
                n += 1
            toks.append(0x80 | (n - 1))
        else:
            aq = min(255, (a + 8) // 17 * 17)   # 16 alfaszint: jobb tömörítés, nem látható különbség
            c = rgb565(r, g, b)
            n = 1
            while i + n < len(px) and n < 128:
                r2, g2, b2, a2 = px[i + n]
                if a2 < 8 or min(255, (a2 + 8) // 17 * 17) != aq or rgb565(r2, g2, b2) != c:
                    break
                n += 1
            toks += [n - 1, aq, c & 0xFF, c >> 8]
        i += n
    return bytes(toks)


def main():
    out = ["// GENERÁLT FÁJL - ne szerkeszd kézzel! (python3 tools/make_aux_icons.py)",
           "// A gépek eredeti AUX ikonjai (assets/aux_icons/), RLE: lásd tools/make_aux_icons.py",
           "#pragma once", "#include <stdint.h>", "", f"#define AUX_BMP_SIZE {SIZE}", "",
           "enum AuxBmp : uint8_t {"]
    out += [f"  {n}," for n, _ in ICONS] + ["  AUX_BMP_COUNT,", "  AUX_BMP_NONE = 0xFF", "};", ""]
    total = raw_total = rle_max = 0
    meta = []
    for name, f in ICONS:
        rle = encode(render(ROOT / "assets" / "aux_icons" / f"{f}.svg", SIZE).convert("RGBA"))
        co = zlib.compressobj(9, zlib.DEFLATED, -15, 9)
        data = co.compress(rle) + co.flush()
        meta.append((name, len(rle), zlib.crc32(rle)))
        raw_total += len(rle)
        rle_max = max(rle_max, len(rle))
        total += len(data)
        out.append(f"static const uint8_t AUXBMP_{name}[{len(data)}] = {{")
        for k in range(0, len(data), 24):
            out.append("  " + ", ".join(f"0x{b:02X}" for b in data[k:k + 24]) + ",")
        out.append("};")
    out += ["", f"#define AUX_RLE_MAX {rle_max}   // a leghosszabb kibontott RLE (a kibontó puffer mérete)", "",
            "// z: DEFLATE (nyers), zlen: hossza; rlen: a kibontott RLE hossza, crc: annak CRC32-je (teszthez)",
            "struct AuxBmpData { const uint8_t* z; uint16_t zlen; uint16_t rlen; uint32_t crc; };",
            "static const AuxBmpData AUX_BMPS[AUX_BMP_COUNT] = {"]
    out += [f"  {{AUXBMP_{n}, sizeof(AUXBMP_{n}), {rl}, 0x{crc:08X}u}}," for n, rl, crc in meta] + ["};", ""]
    OUT.write_text("\n".join(out), encoding="utf-8")
    print(f"{OUT.relative_to(ROOT)}: {len(ICONS)} ikon, {total} bájt (RLE: {raw_total}, {SIZE}x{SIZE})")


if __name__ == "__main__":
    main()
