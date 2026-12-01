#pragma once
// A gépek eredeti AUX ikonjainak kibontása (src/aux_icons_gen.h, RLE: tools/make_aux_icons.py)
// egy w*h méretű RGB565 pufferbe, a gomb háttérszínére simítva. Hardverfüggetlen (natívan tesztelt).
#include <stdint.h>
#include "aux_icons_gen.h"

inline uint16_t auxBlend565(uint16_t fg, uint16_t bg, uint8_t a) {
  if (a >= 250) return fg;
  if (a < 6) return bg;
  uint32_t r = ((fg >> 11) * a + (bg >> 11) * (255 - a)) / 255;
  uint32_t g = (((fg >> 5) & 0x3F) * a + ((bg >> 5) & 0x3F) * (255 - a)) / 255;
  uint32_t b = ((fg & 0x1F) * a + (bg & 0x1F) * (255 - a)) / 255;
  return (uint16_t)((r << 11) | (g << 5) | b);
}

// true, ha a kép hibátlanul kitöltötte a puffert (AUX_BMP_SIZE x AUX_BMP_SIZE képpont)
inline bool auxBmpDecode(uint8_t idx, uint16_t* dst, uint16_t bg) {
  if (idx >= AUX_BMP_COUNT) return false;
  const AuxBmpData& b = AUX_BMPS[idx];
  const uint32_t total = (uint32_t)AUX_BMP_SIZE * AUX_BMP_SIZE;
  uint32_t o = 0, i = 0;
  while (i < b.len && o < total) {
    uint8_t t = b.rle[i++];
    uint32_t n = (uint32_t)(t & 0x7F) + 1;
    uint16_t c = bg;
    if (!(t & 0x80)) {
      if (i + 3 > b.len) return false;
      uint8_t a = b.rle[i];
      uint16_t fg = (uint16_t)(b.rle[i + 1] | (b.rle[i + 2] << 8));
      i += 3;
      c = auxBlend565(fg, bg, a);
    }
    if (o + n > total) return false;
    while (n--) dst[o++] = c;
  }
  return o == total && i == b.len;
}
