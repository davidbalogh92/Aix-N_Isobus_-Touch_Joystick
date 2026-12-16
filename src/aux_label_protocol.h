/*
 * aux_label_protocol.h – AUX-N funkció címkék: gépvezérlő -> AUX-N bemeneti eszköz (Touch Joystick)
 *
 * HITELES PÉLDÁNY: github.com/davidbalogh92/Aix-N_Isobus_-Touch_Joystick, src/aux_label_protocol.h
 * A gépvezérlők (vetőgép V2: protocol/, szóró, permetező: protocol/) változtatás nélkül veszik át.
 * Terv: Touch Joystick docs/TERV_aux_ikonok.md
 *
 * Miért kell: az AUX-N hozzárendelést (Auxiliary Assignment Type 2) a terminál a GÉPNEK küldi, a funkció
 * képe pedig a gép object pooljában van. A bemeneti eszköz (joystick) ezért nem tudja, mi van a gombján.
 * A gép tudja (ő kapja a hozzárendelést), így ő küldi el: "a 0x91 című eszköz 200-as bemenetén
 * a(z) VETÉS BE/KI funkcióm van, most BE". A joystick a közös katalógus szerint ikont és nevet rajzol.
 *
 * Önálló fejléc: csak <stdint.h>, <stdbool.h>, <stddef.h>. C99 és C++11 alatt is fordul.
 *
 * Átvitel: ISOBUS Proprietary B (PGN 0xFFA5), broadcast, prioritás 6, mindig 8 bájt, little-endian.
 *
 *  bájt 0   üzenet: AUXL_MSG_LABEL (címke) / AUXL_MSG_CLEAR (a bemenetről lekerült a funkciónk)
 *  bájt 1   a bemeneti eszköz (joystick) forráscíme
 *  bájt 2-3 a bemenet objektum-azonosítója (a joystick poolja szerint, pl. 200..207)
 *  bájt 4-5 katalógus-azonosító (AUXL_CAT_*), CLEAR-nél 0
 *  bájt 6   jelzők (AUXL_FLAG_*), felső 4 bit: a küldő gép ikonkészlete (AUXL_ICONSET_*)
 *  bájt 7   állapot: 0 = ki, 1 = be, AUXL_STATE_NONE = nincs (nem kapcsoló jellegű funkció)
 *
 * Időzítés (gép): a teljes lista AUXL_REFRESH_MS időnként (lassú körben, hogy a később bekapcsolt joystick is
 * megkapja), hozzárendelés-változáskor és kapcsoló-állapot változáskor azonnal az érintett sor(ok).
 * Joystick: a címke AUXL_EXPIRE_MS után frissítés nélkül lejár (a gép eltűnt / kikapcsolt).
 */
#ifndef AUX_LABEL_PROTOCOL_H
#define AUX_LABEL_PROTOCOL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Minden nem visszafelé kompatibilis változásnál növelendő. A katalógus bővítése nem ilyen. */
#define AUXL_PROTOCOL_VERSION 1u

#define AUXL_PGN 0xFFA5u /* Proprietary B, 65445, broadcast */
#define AUXL_FRAME_LEN 8u
#define AUXL_PRIORITY 6u

#define AUXL_MSG_LABEL 0x01u
#define AUXL_MSG_CLEAR 0x02u

#define AUXL_FLAG_HOLD 0x01u   /* tartásos (nyomva tartás alatt működik / ismétel) */
#define AUXL_FLAG_TOGGLE 0x02u /* kapcsoló: a 7. bájt be/ki állapotot hordoz */

/* Ikonkészlet (a 6. bájt felső 4 bitje): a közös funkciók (1..49) számát több gép is küldi, de mindegyiknek
 * saját ikonja van a VT-n – a joystick ez alapján rajzolja a küldő gép ikonját. A gépfüggő tartományok
 * (50..) ikonja úgyis egyértelmű. 0 = alap (vetőgép V2 ikonok; a régi, ezt nem küldő gépek is ezt kapják),
 * a régi joystick a felső biteket figyelmen kívül hagyja – visszafelé kompatibilis. */
#define AUXL_FLAG_ICONSET_MASK 0xF0u
#define AUXL_FLAG_ICONSET_SHIFT 4u
#define AUXL_ICONSET_DEFAULT 0u /* vetőgép V2 / alap */
#define AUXL_ICONSET_SPRAYER 1u /* permetező (folyadékkijuttató) */
#define AUXL_ICONSET_SPREADER 2u /* szóró */
#define AUXL_ICONSET_FLAGS(set) ((uint8_t)(((set) << AUXL_FLAG_ICONSET_SHIFT) & AUXL_FLAG_ICONSET_MASK))
#define AUXL_ICONSET_OF(flags) ((uint8_t)(((flags) & AUXL_FLAG_ICONSET_MASK) >> AUXL_FLAG_ICONSET_SHIFT))

#define AUXL_STATE_OFF 0x00u
#define AUXL_STATE_ON 0x01u
#define AUXL_STATE_NONE 0xFFu

#define AUXL_REFRESH_MS 2000u
#define AUXL_EXPIRE_MS 7000u

/* ------------------------------------------------------------------------ */
/* Közös katalógus. A szám soha nem változhat, csak új jöhet hozzá.          */
/* Közös 1..49, szóró 50..99, vetőgép 100..149, permetező 150..199,           */
/* hidraulika (permetező hidraulikamodul, később más gép is) 200..249.        */
/* ------------------------------------------------------------------------ */
enum {
    AUXL_CAT_NONE = 0,
    /* közös */
    AUXL_CAT_MASTER = 1,      /* fő kapcsoló / munka be-ki (vetőgépen: vetés be/ki) */
    AUXL_CAT_RATE_PLUS = 2,   /* adag + */
    AUXL_CAT_RATE_MINUS = 3,  /* adag - */
    AUXL_CAT_RATE_100 = 4,    /* adag 100 % (alapérték) */
    AUXL_CAT_SEC_AUTO = 5,    /* automata szakaszolás be/ki */
    AUXL_CAT_LAMP1 = 6,       /* munkalámpa 1 */
    AUXL_CAT_LAMP2 = 7,       /* munkalámpa 2 */
    AUXL_CAT_ACK = 8,         /* riasztás nyugtázása */
    AUXL_CAT_MANUAL_AUTO = 9, /* kézi / automata */
    /* szóró */
    AUXL_CAT_SPREAD = 50,     /* szórás be/ki */
    AUXL_CAT_BORDER = 51,     /* határszórás be/ki */
    /* vetőgép */
    AUXL_CAT_METER1 = 100,    /* 1. adagoló be/ki */
    AUXL_CAT_METER2 = 101,    /* 2. adagoló be/ki */
    AUXL_CAT_CRANK = 102,     /* leforgatás (nyomva tartva) */
    AUXL_CAT_MARKER = 103,    /* hidraulika: nyomjelző / egyéb (szelep) */
    AUXL_CAT_FAN_REV = 104,   /* hűtő / ventilátor visszafúvás */
    /* permetező (folyadékkijuttató) */
    AUXL_CAT_SEC_L_CLOSE = 150,  /* szakasz zár balról (sorban) */
    AUXL_CAT_SEC_L_OPEN = 151,   /* szakasz nyit balról */
    AUXL_CAT_SEC_R_OPEN = 152,   /* szakasz nyit jobbról */
    AUXL_CAT_SEC_R_CLOSE = 153,  /* szakasz zár jobbról */
    AUXL_CAT_SEC_ALL = 154,      /* minden szakasz be/ki */
    AUXL_CAT_EDGE_L = 155,       /* bal szélső fúvóka be/ki */
    AUXL_CAT_EDGE_R = 156,       /* jobb szélső fúvóka be/ki */
    AUXL_CAT_NOZ_AUTO = 157,     /* fúvókaváltás automata be/ki */
    AUXL_CAT_DROP_PLUS = 158,    /* cseppméret + (nagyobb fúvóka) */
    AUXL_CAT_DROP_MINUS = 159,   /* cseppméret - */
    AUXL_CAT_SECTION1 = 160,     /* n. szakasz be/ki: AUXL_CAT_SECTION1 + (n - 1), n = 1..16 */
    AUXL_CAT_SECTION16 = 175,
    /* hidraulika (nyomva tartásos): parancsonként két irány */
    AUXL_CAT_HYD_LIFT_UP = 200,
    AUXL_CAT_HYD_LIFT_DOWN = 201,
    AUXL_CAT_HYD_TILT_LEFT = 202,
    AUXL_CAT_HYD_TILT_RIGHT = 203,
    AUXL_CAT_HYD_WINGL_UP = 204,
    AUXL_CAT_HYD_WINGL_DOWN = 205,
    AUXL_CAT_HYD_WINGR_UP = 206,
    AUXL_CAT_HYD_WINGR_DOWN = 207,
    AUXL_CAT_HYD_LOCK = 208,
    AUXL_CAT_HYD_UNLOCK = 209,
    AUXL_CAT_HYD_DRAWBAR_LEFT = 210,
    AUXL_CAT_HYD_DRAWBAR_RIGHT = 211,
    AUXL_CAT_HYD_AUX1_A = 212,
    AUXL_CAT_HYD_AUX1_B = 213,
    AUXL_CAT_HYD_AUX2_A = 214,
    AUXL_CAT_HYD_AUX2_B = 215,
    AUXL_CAT_HYD_FOLD1_OPEN = 216, /* n. nyitószelep: OPEN = 216 + 2 * (n - 1), CLOSE = OPEN + 1, n = 1..4 */
    AUXL_CAT_HYD_FOLD1_CLOSE = 217,
    AUXL_CAT_HYD_FOLD2_OPEN = 218,
    AUXL_CAT_HYD_FOLD2_CLOSE = 219,
    AUXL_CAT_HYD_FOLD3_OPEN = 220,
    AUXL_CAT_HYD_FOLD3_CLOSE = 221,
    AUXL_CAT_HYD_FOLD4_OPEN = 222,
    AUXL_CAT_HYD_FOLD4_CLOSE = 223,
    AUXL_CAT_HYD_FOLD_OPEN = 224,  /* teljes keret nyitás (sorrend szerint) */
    AUXL_CAT_HYD_FOLD_CLOSE = 225  /* teljes keret csukás */
};

typedef struct {
    uint8_t msg;          /* AUXL_MSG_* */
    uint8_t input_addr;   /* a bemeneti eszköz címe */
    uint16_t input_obj;   /* bemenet objektum-azonosító */
    uint16_t catalog;     /* AUXL_CAT_* */
    uint8_t flags;        /* AUXL_FLAG_* */
    uint8_t state;        /* AUXL_STATE_* */
} auxl_label_t;

static inline void auxl_encode(const auxl_label_t *l, uint8_t *f) {
    f[0] = l->msg;
    f[1] = l->input_addr;
    f[2] = (uint8_t)(l->input_obj & 0xFFu);
    f[3] = (uint8_t)(l->input_obj >> 8);
    f[4] = (uint8_t)(l->catalog & 0xFFu);
    f[5] = (uint8_t)(l->catalog >> 8);
    f[6] = l->flags;
    f[7] = l->state;
}

/* true, ha érvényes címke / törlés üzenet */
static inline bool auxl_decode(const uint8_t *f, size_t len, auxl_label_t *l) {
    if (f == NULL || l == NULL || len < AUXL_FRAME_LEN) return false;
    if (f[0] != AUXL_MSG_LABEL && f[0] != AUXL_MSG_CLEAR) return false;
    l->msg = f[0];
    l->input_addr = f[1];
    l->input_obj = (uint16_t)(f[2] | (f[3] << 8));
    l->catalog = (uint16_t)(f[4] | (f[5] << 8));
    l->flags = f[6];
    l->state = f[7];
    return true;
}

/* A 29 bites CAN azonosítóból: true, ha ez a címke PGN (a PDU2 alakot nézi, a prioritást nem) */
static inline bool auxl_is_label_id(uint32_t can_id) {
    return ((can_id >> 8) & 0x3FFFFu) == AUXL_PGN;
}

#ifdef __cplusplus
}
#endif

#endif /* AUX_LABEL_PROTOCOL_H */
