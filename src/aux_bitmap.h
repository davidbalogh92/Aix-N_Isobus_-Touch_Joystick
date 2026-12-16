#pragma once
// A gépek eredeti AUX ikonjainak kibontása (src/aux_icons_gen.h: DEFLATE(RLE), tools/make_aux_icons.py)
// egy w*h méretű RGB565 pufferbe, a gomb háttérszínére simítva. Hardverfüggetlen (natívan tesztelt).
#include <stdint.h>
#include "aux_icons_gen.h"
#include "aux_inflate.h"

// 1. lépés: DEFLATE -> RLE a pufferbe (legalább AUX_RLE_MAX bájt). A kibontott hossz, vagy -1 hiba esetén.
inline int32_t auxBmpInflate(uint8_t idx, uint8_t* rle, uint32_t cap) {
  if (idx >= AUX_BMP_COUNT) return -1;
  const AuxBmpData& b = AUX_BMPS[idx];
  if (cap < b.rlen) return -1;
  int32_t n = auxinf::inflate(b.z, b.zlen, rle, b.rlen);
  return n == (int32_t)b.rlen ? n : -1;
}

inline uint16_t auxBlend565(uint16_t fg, uint16_t bg, uint8_t a) {
  if (a >= 250) return fg;
  if (a < 6) return bg;
  uint32_t r = ((fg >> 11) * a + (bg >> 11) * (255 - a)) / 255;
  uint32_t g = (((fg >> 5) & 0x3F) * a + ((bg >> 5) & 0x3F) * (255 - a)) / 255;
  uint32_t b = ((fg & 0x1F) * a + (bg & 0x1F) * (255 - a)) / 255;
  return (uint16_t)((r << 11) | (g << 5) | b);
}

// true, ha a kép hibátlanul kitöltötte a puffert (AUX_BMP_SIZE x AUX_BMP_SIZE képpont)
// (a kibontó puffer statikus: csak a rajzoló szálból hívható)
inline bool auxBmpDecode(uint8_t idx, uint16_t* dst, uint16_t bg) {
  static uint8_t rle[AUX_RLE_MAX];
  const int32_t len = auxBmpInflate(idx, rle, sizeof(rle));
  if (len < 0) return false;
  const uint32_t total = (uint32_t)AUX_BMP_SIZE * AUX_BMP_SIZE, n_in = (uint32_t)len;
  uint32_t o = 0, i = 0;
  while (i < n_in && o < total) {
    uint8_t t = rle[i++];
    uint32_t n = (uint32_t)(t & 0x7F) + 1;
    uint16_t c = bg;
    if (!(t & 0x80)) {
      if (i + 3 > n_in) return false;
      uint8_t a = rle[i];
      uint16_t fg = (uint16_t)(rle[i + 1] | (rle[i + 2] << 8));
      i += 3;
      c = auxBlend565(fg, bg, a);
    }
    if (o + n > total) return false;
    while (n--) dst[o++] = c;
  }
  return o == total && i == n_in;
}
