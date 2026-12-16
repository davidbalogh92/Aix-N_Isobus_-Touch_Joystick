#pragma once
// Kis, önálló DEFLATE (RFC 1951, nyers – fejléc nélkül) kicsomagoló az AUX ikonokhoz (tools/make_aux_icons.py).
// Mark Adler "puff" felépítését követi: bitenkénti kanonikus Huffman-dekódolás, a kimenet egyben a
// visszahivatkozások ablaka (ezért az egész kimenet egy pufferbe megy – az ikonoknál ez legfeljebb néhány kB).
// Lassabb, mint a táblás dekóderek, de egy 72x72-es ikon így is ~1 ms alatt kész. Hardverfüggetlen,
// natívan tesztelt (test/native_test.cpp: minden ikon CRC-je egyezik a tömörítés előttivel).
#include <stdint.h>

namespace auxinf {

struct State {
  const uint8_t* in;
  uint32_t inLen, inPos;
  uint32_t bitBuf, bitCnt;
  uint8_t* out;
  uint32_t outCap, outPos;
  bool err;
};

inline uint32_t bits(State& s, uint32_t need) {
  uint32_t v = s.bitBuf;
  while (s.bitCnt < need) {
    if (s.inPos >= s.inLen) { s.err = true; return 0; }
    v |= (uint32_t)s.in[s.inPos++] << s.bitCnt;
    s.bitCnt += 8;
  }
  s.bitBuf = v >> need;
  s.bitCnt -= need;
  return v & ((1u << need) - 1u);
}

struct Huff {
  int16_t count[16];   // hány kód van az egyes hosszakon
  int16_t* symbol;     // a szimbólumok kanonikus sorrendben
};

// false: túlírt (érvénytelen) kódkészlet. Hiányos készletet elfogadunk (a dekódolás hibát ad, ha oda ér).
inline bool construct(Huff& h, const uint8_t* length, int n) {
  for (int l = 0; l < 16; l++) h.count[l] = 0;
  for (int i = 0; i < n; i++) h.count[length[i]]++;
  if (h.count[0] == n) return true;   // nincs kód
  int left = 1;
  for (int l = 1; l < 16; l++) {
    left <<= 1;
    left -= h.count[l];
    if (left < 0) return false;
  }
  int16_t offs[16];
  offs[1] = 0;
  for (int l = 1; l < 15; l++) offs[l + 1] = (int16_t)(offs[l] + h.count[l]);
  for (int i = 0; i < n; i++)
    if (length[i] != 0) h.symbol[offs[length[i]]++] = (int16_t)i;
  return true;
}

inline int decode(State& s, const Huff& h) {
  int code = 0, first = 0, index = 0;
  for (int l = 1; l < 16; l++) {
    code |= (int)bits(s, 1);
    if (s.err) return -1;
    int count = h.count[l];
    if (code - count < first) return h.symbol[index + (code - first)];
    index += count;
    first += count;
    first <<= 1;
    code <<= 1;
  }
  return -1;   // nincs ilyen kód
}

inline bool codes(State& s, const Huff& lencode, const Huff& distcode) {
  static const uint16_t lbase[29] = {3,  4,  5,  6,  7,  8,  9,  10, 11,  13,  15,  17,  19,  23, 27,
                                     31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258};
  static const uint8_t lext[29] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};
  static const uint16_t dbase[30] = {1,   2,   3,   4,   5,   7,    9,    13,   17,   25,   33,   49,   65,    97,    129,
                                     193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577};
  static const uint8_t dext[30] = {0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13};
  for (;;) {
    int sym = decode(s, lencode);
    if (sym < 0 || s.err) return false;
    if (sym < 256) {
      if (s.outPos >= s.outCap) return false;
      s.out[s.outPos++] = (uint8_t)sym;
    } else if (sym == 256) {
      return true;
    } else {
      sym -= 257;
      if (sym >= 29) return false;
      uint32_t len = lbase[sym] + bits(s, lext[sym]);
      int ds = decode(s, distcode);
      if (ds < 0 || ds >= 30 || s.err) return false;
      uint32_t dist = dbase[ds] + bits(s, dext[ds]);
      if (s.err || dist > s.outPos || s.outPos + len > s.outCap) return false;
      for (uint32_t k = 0; k < len; k++, s.outPos++) s.out[s.outPos] = s.out[s.outPos - dist];
    }
  }
}

inline bool stored(State& s) {
  s.bitBuf = 0;   // a blokk bájthatáron kezdődik
  s.bitCnt = 0;
  if (s.inPos + 4 > s.inLen) return false;
  uint32_t len = s.in[s.inPos] | (s.in[s.inPos + 1] << 8);
  uint32_t nlen = s.in[s.inPos + 2] | (s.in[s.inPos + 3] << 8);
  s.inPos += 4;
  if (len != (~nlen & 0xFFFFu) || s.inPos + len > s.inLen || s.outPos + len > s.outCap) return false;
  for (uint32_t k = 0; k < len; k++) s.out[s.outPos++] = s.in[s.inPos++];
  return true;
}

inline bool fixedBlock(State& s) {
  int16_t lsym[288], dsym[30];
  Huff lc{{0}, lsym}, dc{{0}, dsym};
  uint8_t len[288];
  int i = 0;
  for (; i < 144; i++) len[i] = 8;
  for (; i < 256; i++) len[i] = 9;
  for (; i < 280; i++) len[i] = 7;
  for (; i < 288; i++) len[i] = 8;
  construct(lc, len, 288);
  for (i = 0; i < 30; i++) len[i] = 5;
  construct(dc, len, 30);
  return codes(s, lc, dc);
}

inline bool dynamicBlock(State& s) {
  static const uint8_t order[19] = {16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};
  int16_t lsym[288], dsym[30];
  Huff lc{{0}, lsym}, dc{{0}, dsym};
  uint8_t len[288 + 30];
  int nlen = (int)bits(s, 5) + 257, ndist = (int)bits(s, 5) + 1, ncode = (int)bits(s, 4) + 4;
  if (s.err || nlen > 286 || ndist > 30) return false;
  int idx = 0;
  for (; idx < ncode; idx++) len[order[idx]] = (uint8_t)bits(s, 3);
  for (; idx < 19; idx++) len[order[idx]] = 0;
  if (s.err || !construct(lc, len, 19)) return false;
  idx = 0;
  while (idx < nlen + ndist) {
    int sym = decode(s, lc);
    if (sym < 0 || s.err) return false;
    if (sym < 16) {
      len[idx++] = (uint8_t)sym;
      continue;
    }
    uint8_t v = 0;
    int rep;
    if (sym == 16) {
      if (idx == 0) return false;
      v = len[idx - 1];
      rep = 3 + (int)bits(s, 2);
    } else if (sym == 17) {
      rep = 3 + (int)bits(s, 3);
    } else {
      rep = 11 + (int)bits(s, 7);
    }
    if (s.err || idx + rep > nlen + ndist) return false;
    while (rep--) len[idx++] = v;
  }
  if (len[256] == 0) return false;   // nincs blokkvég kód
  if (!construct(lc, len, nlen) || !construct(dc, len + nlen, ndist)) return false;
  return codes(s, lc, dc);
}

// Nyers DEFLATE adat kicsomagolása; a kimenet hossza, vagy -1 hiba / túl kicsi puffer esetén.
inline int32_t inflate(const uint8_t* in, uint32_t inLen, uint8_t* out, uint32_t outCap) {
  State s{in, inLen, 0, 0, 0, out, outCap, 0, false};
  uint32_t last;
  do {
    last = bits(s, 1);
    uint32_t type = bits(s, 2);
    if (s.err) return -1;
    bool ok = type == 0 ? stored(s) : type == 1 ? fixedBlock(s) : type == 2 ? dynamicBlock(s) : false;
    if (!ok || s.err) return -1;
  } while (!last);
  return (int32_t)s.outPos;
}

}  // namespace auxinf
