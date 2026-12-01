/* Genererad av tools/huset.mjs ur Thohig/tornet f58dc9c. Ändra inte för hand. */
#ifndef HUSET_H
#define HUSET_H

/* världens mått (världsenheter; en pixel i bilden är PX enheter) */
#define PX 2
#define FLOOR_H 112
#define ROOF_Y 140
#define GROUND_Y 1932
#define W 1354
#define H 2328
#define LAND_X0 250
#define DOOR_X 282
#define INNER_X1 619
#define SHAFT_X0 624
#define SHAFT_W 104
#define BX0 60
#define BX1 1198
#define CAR_H 84
#define FLOORS 19
#define TOP 18
#define LOBBY 3
#define STATION 0
#define SKY_F 9
#define SEAM_F 11
#define DOCK 2
#define CONTROL 2
#define BREAK_F 1
#define ROOF_F 18
#define MEZZ 4
#define TERRACE_F 11
#define FLOOR_Y(f) (GROUND_Y - ((f) - LOBBY) * FLOOR_H)
#define SURF(f) (FLOOR_Y(f) - 4)

/* tornets högerkant på varje våning (indrag ovanför sky lobbyn) */
static const short tower_x1[FLOORS] = { 1198, 1198, 1198, 1198, 1198, 1198, 1198, 1198, 1198, 1198, 1198, 966, 966, 966, 966, 966, 966, 966, 966 };

/* våningarna nerifrån och upp: etikett, namn, tema och temats färg */
typedef struct { const char *etikett; const char *namn; const char *tema; unsigned long acc; } Vaning;
static const Vaning vaningar[FLOORS] = {
	{ "TB", "Tornplan T-bana", "station", 0x3b6ea5 },
	{ "P2", "Garage", "garage", 0x606977 },
	{ "P1", "Garage & lastkaj", "dock", 0x6c6865 },
	{ "E", "Entr\216", "lobby", 0xbd6d91 },
	{ "1", "Glada Tanden Tandv\214rd", "dentist", 0x409991 },
	{ "2", "Pixel & Planka Spelstudio", "game", 0xbd5386 },
	{ "3", "Rymdkakan Reklambyr\214", "ad", 0xbd913b },
	{ "4", "Kvarnstr\232m Advokater", "law", 0x927440 },
	{ "5", "Guldbanken", "bank", 0x9d7726 },
	{ "6", "Sky Lobby & Sky Caf\216", "sky", 0x4695b8 },
	{ "7", "Kanal 97 FM", "radio", 0xab3569 },
	{ "8", "Svettis Aerobic", "aerobic", 0x389a5c },
	{ "9", "Modemkungen ISP", "server", 0x2c87af },
	{ "10", "Vovve Spa", "spa", 0xa64eb3 },
	{ "11", "Quasar Laboratorium", "lab", 0x309287 },
	{ "12", "Bost\212der", "apartments", 0xb7832b },
	{ "13", "Bost\212der", "apartments", 0xb7832b },
	{ "14", "Bost\212der", "apartments", 0xb7832b },
	{ "T", "Takterrassen", "roof", 0x389a5c },
};

/* hissarna: våningarna som bitmasker (bit f = våning f) */
typedef struct {
	const char *namn; unsigned long farg;
	short x;              /* schaktets vänsterkant (shaftX) */
	short minF, maxF, topF;
	unsigned long stops;  /* där nedre däcket stannar */
	unsigned long serves; /* där folk kliver på och av (båda däcken) */
	char express, facade;
} HissGeom;
#define HISSAR 8
static const HissGeom hissar[HISSAR] = {
	{ "L1", 0xc0392b, 624, 0, 8, 8, 0x0001ff, 0x0001ff, 0, 0 },
	{ "L2", 0xd35400, 740, 0, 8, 8, 0x0001ff, 0x0001ff, 0, 0 },
	{ "X1", 0xd4a017, 972, 0, 9, 10, 0x000209, 0x00061b, 1, 0 },
	{ "X2", 0xb8860b, 1088, 3, 9, 10, 0x000208, 0x000618, 1, 0 },
	{ "H1", 0x008080, 624, 9, 18, 18, 0x07fe00, 0x07fe00, 0, 0 },
	{ "H2", 0x2a5db0, 740, 9, 18, 18, 0x07fe00, 0x07fe00, 0, 0 },
	{ "V", 0x808080, 856, 0, 18, 18, 0x07ffff, 0x07ffff, 0, 0 },
	{ "P", 0x93379e, 1220, 0, 18, 18, 0x040209, 0x040209, 0, 1 },
};

/* himlen över dygnet (SKY i view.js): timme, färgen högst upp och längst ner */
typedef struct { float h; unsigned long a, b; } HimmelPunkt;
#define HIMMEL_PUNKTER 8
static const HimmelPunkt himmel_punkter[HIMMEL_PUNKTER] = {
	{ 0.0f, 0x120d2e, 0x2a1d55 },
	{ 6.0f, 0x2b1f63, 0xff8f7a },
	{ 7.6f, 0x5bb4ff, 0xffd9a0 },
	{ 11.0f, 0x3fa6ff, 0xbfeaff },
	{ 16.5f, 0x4f8fe6, 0xffd394 },
	{ 18.6f, 0x4a2f86, 0xff7d6b },
	{ 19.8f, 0x191340, 0x4a2f7a },
	{ 24.0f, 0x120d2e, 0x2a1d55 },
};

/* typsnittet 3x5 per Mac Roman-kod: bredd (0 = saknas), raderna och accentraden (vänstra pixeln = högsta biten) */
typedef struct { unsigned char w; unsigned char rad[5]; unsigned char acc; } Glyf;
static const Glyf glyfer[256] = {
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 0 */
	{ 5, { 0, 4, 14, 31, 0 }, 0 }, /* 1 */
	{ 5, { 0, 31, 14, 4, 0 }, 0 }, /* 2 */
	{ 5, { 4, 2, 31, 2, 4 }, 0 }, /* 3 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 4 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 5 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 6 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 7 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 8 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 9 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 10 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 11 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 12 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 13 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 14 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 15 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 16 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 17 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 18 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 19 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 20 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 21 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 22 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 23 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 24 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 25 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 26 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 27 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 28 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 29 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 30 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 31 */
	{ 2, { 0, 0, 0, 0, 0 }, 0 }, /* 32 */
	{ 1, { 1, 1, 1, 0, 1 }, 0 }, /* 33 */
	{ 3, { 5, 5, 0, 0, 0 }, 0 }, /* 34 */
	{ 3, { 5, 7, 5, 7, 5 }, 0 }, /* 35 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 36 */
	{ 3, { 5, 1, 2, 4, 5 }, 0 }, /* 37 */
	{ 3, { 2, 5, 2, 5, 3 }, 0 }, /* 38 */
	{ 1, { 1, 1, 0, 0, 0 }, 0 }, /* 39 */
	{ 2, { 1, 2, 2, 2, 1 }, 0 }, /* 40 */
	{ 2, { 2, 1, 1, 1, 2 }, 0 }, /* 41 */
	{ 3, { 0, 5, 2, 5, 0 }, 0 }, /* 42 */
	{ 3, { 0, 2, 7, 2, 0 }, 0 }, /* 43 */
	{ 1, { 0, 0, 0, 1, 1 }, 0 }, /* 44 */
	{ 2, { 0, 0, 3, 0, 0 }, 0 }, /* 45 */
	{ 1, { 0, 0, 0, 0, 1 }, 0 }, /* 46 */
	{ 3, { 1, 1, 2, 4, 4 }, 0 }, /* 47 */
	{ 3, { 7, 5, 5, 5, 7 }, 0 }, /* 48 */
	{ 3, { 2, 6, 2, 2, 7 }, 0 }, /* 49 */
	{ 3, { 6, 1, 2, 4, 7 }, 0 }, /* 50 */
	{ 3, { 6, 1, 2, 1, 6 }, 0 }, /* 51 */
	{ 3, { 5, 5, 7, 1, 1 }, 0 }, /* 52 */
	{ 3, { 7, 4, 6, 1, 6 }, 0 }, /* 53 */
	{ 3, { 3, 4, 7, 5, 7 }, 0 }, /* 54 */
	{ 3, { 7, 1, 2, 2, 2 }, 0 }, /* 55 */
	{ 3, { 7, 5, 7, 5, 7 }, 0 }, /* 56 */
	{ 3, { 7, 5, 7, 1, 6 }, 0 }, /* 57 */
	{ 1, { 0, 1, 0, 1, 0 }, 0 }, /* 58 */
	{ 1, { 0, 1, 0, 1, 1 }, 0 }, /* 59 */
	{ 3, { 1, 2, 4, 2, 1 }, 0 }, /* 60 */
	{ 3, { 0, 7, 0, 7, 0 }, 0 }, /* 61 */
	{ 3, { 4, 2, 1, 2, 4 }, 0 }, /* 62 */
	{ 3, { 6, 1, 2, 0, 2 }, 0 }, /* 63 */
	{ 3, { 7, 5, 5, 4, 3 }, 0 }, /* 64 */
	{ 3, { 2, 5, 7, 5, 5 }, 0 }, /* 65 */
	{ 3, { 6, 5, 6, 5, 6 }, 0 }, /* 66 */
	{ 3, { 3, 4, 4, 4, 3 }, 0 }, /* 67 */
	{ 3, { 6, 5, 5, 5, 6 }, 0 }, /* 68 */
	{ 3, { 7, 4, 6, 4, 7 }, 0 }, /* 69 */
	{ 3, { 7, 4, 6, 4, 4 }, 0 }, /* 70 */
	{ 3, { 3, 4, 5, 5, 3 }, 0 }, /* 71 */
	{ 3, { 5, 5, 7, 5, 5 }, 0 }, /* 72 */
	{ 3, { 7, 2, 2, 2, 7 }, 0 }, /* 73 */
	{ 3, { 1, 1, 1, 5, 2 }, 0 }, /* 74 */
	{ 3, { 5, 5, 6, 5, 5 }, 0 }, /* 75 */
	{ 3, { 4, 4, 4, 4, 7 }, 0 }, /* 76 */
	{ 5, { 17, 27, 21, 17, 17 }, 0 }, /* 77 */
	{ 4, { 9, 13, 11, 9, 9 }, 0 }, /* 78 */
	{ 3, { 2, 5, 5, 5, 2 }, 0 }, /* 79 */
	{ 3, { 6, 5, 6, 4, 4 }, 0 }, /* 80 */
	{ 3, { 2, 5, 5, 6, 3 }, 0 }, /* 81 */
	{ 3, { 6, 5, 6, 5, 5 }, 0 }, /* 82 */
	{ 3, { 3, 4, 2, 1, 6 }, 0 }, /* 83 */
	{ 3, { 7, 2, 2, 2, 2 }, 0 }, /* 84 */
	{ 3, { 5, 5, 5, 5, 7 }, 0 }, /* 85 */
	{ 3, { 5, 5, 5, 5, 2 }, 0 }, /* 86 */
	{ 5, { 17, 17, 21, 27, 17 }, 0 }, /* 87 */
	{ 3, { 5, 5, 2, 5, 5 }, 0 }, /* 88 */
	{ 3, { 5, 5, 2, 2, 2 }, 0 }, /* 89 */
	{ 3, { 7, 1, 2, 4, 7 }, 0 }, /* 90 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 91 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 92 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 93 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 94 */
	{ 3, { 0, 0, 0, 0, 7 }, 0 }, /* 95 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 96 */
	{ 3, { 2, 5, 7, 5, 5 }, 0 }, /* 97 */
	{ 3, { 6, 5, 6, 5, 6 }, 0 }, /* 98 */
	{ 3, { 3, 4, 4, 4, 3 }, 0 }, /* 99 */
	{ 3, { 6, 5, 5, 5, 6 }, 0 }, /* 100 */
	{ 3, { 7, 4, 6, 4, 7 }, 0 }, /* 101 */
	{ 3, { 7, 4, 6, 4, 4 }, 0 }, /* 102 */
	{ 3, { 3, 4, 5, 5, 3 }, 0 }, /* 103 */
	{ 3, { 5, 5, 7, 5, 5 }, 0 }, /* 104 */
	{ 3, { 7, 2, 2, 2, 7 }, 0 }, /* 105 */
	{ 3, { 1, 1, 1, 5, 2 }, 0 }, /* 106 */
	{ 3, { 5, 5, 6, 5, 5 }, 0 }, /* 107 */
	{ 3, { 4, 4, 4, 4, 7 }, 0 }, /* 108 */
	{ 5, { 17, 27, 21, 17, 17 }, 0 }, /* 109 */
	{ 4, { 9, 13, 11, 9, 9 }, 0 }, /* 110 */
	{ 3, { 2, 5, 5, 5, 2 }, 0 }, /* 111 */
	{ 3, { 6, 5, 6, 4, 4 }, 0 }, /* 112 */
	{ 3, { 2, 5, 5, 6, 3 }, 0 }, /* 113 */
	{ 3, { 6, 5, 6, 5, 5 }, 0 }, /* 114 */
	{ 3, { 3, 4, 2, 1, 6 }, 0 }, /* 115 */
	{ 3, { 7, 2, 2, 2, 2 }, 0 }, /* 116 */
	{ 3, { 5, 5, 5, 5, 7 }, 0 }, /* 117 */
	{ 3, { 5, 5, 5, 5, 2 }, 0 }, /* 118 */
	{ 5, { 17, 17, 21, 27, 17 }, 0 }, /* 119 */
	{ 3, { 5, 5, 2, 5, 5 }, 0 }, /* 120 */
	{ 3, { 5, 5, 2, 2, 2 }, 0 }, /* 121 */
	{ 3, { 7, 1, 2, 4, 7 }, 0 }, /* 122 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 123 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 124 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 125 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 126 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 127 */
	{ 3, { 2, 5, 7, 5, 5 }, 5 }, /* 128 */
	{ 3, { 2, 5, 7, 5, 5 }, 2 }, /* 129 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 130 */
	{ 3, { 7, 4, 6, 4, 7 }, 1 }, /* 131 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 132 */
	{ 3, { 2, 5, 5, 5, 2 }, 5 }, /* 133 */
	{ 3, { 5, 5, 5, 5, 7 }, 5 }, /* 134 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 135 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 136 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 137 */
	{ 3, { 2, 5, 7, 5, 5 }, 5 }, /* 138 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 139 */
	{ 3, { 2, 5, 7, 5, 5 }, 2 }, /* 140 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 141 */
	{ 3, { 7, 4, 6, 4, 7 }, 1 }, /* 142 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 143 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 144 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 145 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 146 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 147 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 148 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 149 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 150 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 151 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 152 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 153 */
	{ 3, { 2, 5, 5, 5, 2 }, 5 }, /* 154 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 155 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 156 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 157 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 158 */
	{ 3, { 5, 5, 5, 5, 7 }, 5 }, /* 159 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 160 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 161 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 162 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 163 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 164 */
	{ 2, { 0, 3, 3, 0, 0 }, 0 }, /* 165 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 166 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 167 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 168 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 169 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 170 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 171 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 172 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 173 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 174 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 175 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 176 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 177 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 178 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 179 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 180 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 181 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 182 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 183 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 184 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 185 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 186 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 187 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 188 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 189 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 190 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 191 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 192 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 193 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 194 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 195 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 196 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 197 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 198 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 199 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 200 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 201 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 202 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 203 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 204 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 205 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 206 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 207 */
	{ 3, { 0, 0, 7, 0, 0 }, 0 }, /* 208 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 209 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 210 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 211 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 212 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 213 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 214 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 215 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 216 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 217 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 218 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 219 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 220 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 221 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 222 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 223 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 224 */
	{ 1, { 0, 0, 1, 0, 0 }, 0 }, /* 225 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 226 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 227 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 228 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 229 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 230 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 231 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 232 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 233 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 234 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 235 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 236 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 237 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 238 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 239 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 240 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 241 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 242 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 243 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 244 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 245 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 246 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 247 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 248 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 249 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 250 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 251 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 252 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 253 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 254 */
	{ 0, { 0, 0, 0, 0, 0 }, 0 }, /* 255 */
};

/* LED-tecknen (pixart.js): kod (1 = ▲, 2 = ▼, annars Mac Roman), bredd och sju rader (vänstra pixeln = högsta biten) */
typedef struct { unsigned char kod, w, rad[7]; } Ledtecken;
#define LEDTECKEN 22
static const Ledtecken ledtecken[LEDTECKEN] = {
	{ 48, 4, { 6, 9, 9, 9, 9, 9, 6 } },
	{ 49, 4, { 2, 6, 2, 2, 2, 2, 7 } },
	{ 50, 4, { 6, 9, 1, 2, 4, 8, 15 } },
	{ 51, 4, { 14, 1, 1, 6, 1, 1, 14 } },
	{ 52, 4, { 9, 9, 9, 15, 1, 1, 1 } },
	{ 53, 4, { 15, 8, 14, 1, 1, 9, 6 } },
	{ 54, 4, { 6, 8, 8, 14, 9, 9, 6 } },
	{ 55, 4, { 15, 1, 2, 2, 4, 4, 4 } },
	{ 56, 4, { 6, 9, 9, 6, 9, 9, 6 } },
	{ 57, 4, { 6, 9, 9, 7, 1, 1, 6 } },
	{ 80, 4, { 14, 9, 9, 14, 8, 8, 8 } },
	{ 69, 4, { 15, 8, 8, 14, 8, 8, 15 } },
	{ 84, 4, { 15, 6, 6, 6, 6, 6, 6 } },
	{ 76, 4, { 8, 8, 8, 8, 8, 8, 15 } },
	{ 72, 4, { 9, 9, 9, 15, 9, 9, 9 } },
	{ 88, 4, { 9, 9, 6, 6, 6, 9, 9 } },
	{ 86, 4, { 9, 9, 9, 9, 9, 6, 6 } },
	{ 75, 4, { 9, 10, 12, 8, 12, 10, 9 } },
	{ 71, 4, { 7, 8, 8, 11, 9, 9, 7 } },
	{ 32, 2, { 0, 0, 0, 0, 0, 0, 0 } },
	{ 1, 5, { 4, 14, 31, 14, 14, 14, 0 } },
	{ 2, 5, { 0, 14, 14, 14, 31, 14, 4 } },
};

/* lastfigurerna: namn, bredd, höjd, förskjutning (dx åt höger) och höjd över fötterna; varje pixel är en färg eller -1 */
typedef struct { const char *namn; int w, h, dx, lift; const long *pix; } Lastfigur;
static const long lastpix_0[48] = { -1L, 0x1a1a1aL, 0x1a1a1aL, -1L, -1L, -1L, 0x3f7cffL, 0x3f7cffL, 0x3f7cffL, 0x3f7cffL, 0x3f7cffL, 0x3f7cffL, 0x3f7cffL, 0x3f7cffL, 0x3f7cffL, 0x3f7cffL, 0x3f7cffL, 0x3f7cffL, 0xffe14dL, 0xffe14dL, 0xffe14dL, 0xffe14dL, 0xffe14dL, 0xffe14dL, 0x3f7cffL, 0x3f7cffL, 0x3f7cffL, 0x3f7cffL, 0x3f7cffL, 0x3f7cffL, 0x3f7cffL, 0x3f7cffL, 0x3f7cffL, 0x3f7cffL, 0x3f7cffL, 0x3f7cffL, 0x3f7cffL, 0x3f7cffL, 0x3f7cffL, 0x3f7cffL, 0x3f7cffL, 0x3f7cffL, 0x1a1a1aL, -1L, -1L, -1L, -1L, 0x1a1a1aL };
static const long lastpix_1[70] = { -1L, -1L, -1L, -1L, -1L, -1L, 0xffffffL, -1L, -1L, -1L, -1L, -1L, -1L, 0xffffffL, -1L, -1L, -1L, -1L, -1L, -1L, 0xffffffL, -1L, -1L, -1L, -1L, -1L, 0xffffffL, -1L, -1L, 0xffe14dL, 0xffe14dL, 0xffe14dL, 0xffe14dL, 0xffe14dL, -1L, 0x36c5d6L, 0x36c5d6L, 0x36c5d6L, 0x36c5d6L, 0x36c5d6L, 0x36c5d6L, 0x36c5d6L, 0x36c5d6L, 0x36c5d6L, 0x36c5d6L, 0x36c5d6L, 0x36c5d6L, 0x36c5d6L, 0x36c5d6L, 0x36c5d6L, 0x36c5d6L, 0x36c5d6L, 0x36c5d6L, 0x36c5d6L, 0x36c5d6L, 0x36c5d6L, 0x36c5d6L, 0x36c5d6L, 0x36c5d6L, 0x36c5d6L, 0x36c5d6L, 0x36c5d6L, 0x36c5d6L, 0x1a1a1aL, -1L, -1L, -1L, -1L, -1L, 0x1a1a1aL };
static const long lastpix_2[20] = { -1L, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, -1L, 0xff5d52L, 0xff5d52L, 0xff5d52L, 0xff5d52L, 0xff5d52L, 0xff5d52L, 0xff5d52L, 0xff5d52L, 0xff5d52L, 0xff5d52L, 0xff5d52L, 0xff5d52L, 0xff5d52L, 0xff5d52L, 0xff5d52L };
static const long lastpix_3[28] = { 0xf5deb3L, 0xf5deb3L, 0xf5deb3L, 0xf5deb3L, 0xf5deb3L, 0xf5deb3L, 0xf5deb3L, 0xf5deb3L, 0xf5deb3L, 0xf5deb3L, 0xff5d52L, 0xf5deb3L, 0xf5deb3L, 0xf5deb3L, 0xf5deb3L, 0xf5deb3L, 0xf5deb3L, 0xf5deb3L, 0xf5deb3L, 0xf5deb3L, 0xf5deb3L, 0xf5deb3L, 0xf5deb3L, 0xf5deb3L, 0xf5deb3L, 0xf5deb3L, 0xf5deb3L, 0xf5deb3L };
static const long lastpix_4[88] = { 0x1a1a1aL, 0x1a1a1aL, -1L, -1L, -1L, -1L, -1L, -1L, -1L, 0x1a1a1aL, -1L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, -1L, -1L, 0x1a1a1aL, -1L, 0xb07a45L, 0xe8d27aL, 0xe8d27aL, 0xb07a45L, -1L, -1L, 0x1a1a1aL, -1L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, -1L, -1L, 0x1a1a1aL, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, -1L, 0x1a1a1aL, 0xb07a45L, 0xe8d27aL, 0xe8d27aL, 0xe8d27aL, 0xe8d27aL, 0xb07a45L, -1L, 0x1a1a1aL, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, -1L, 0x1a1a1aL, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, -1L, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, -1L, 0x5a5a6eL, 0x5a5a6eL, -1L, -1L, -1L, -1L, -1L, -1L, 0x5a5a6eL, 0x5a5a6eL, -1L, -1L, -1L, -1L, -1L };
static const long lastpix_5[84] = { -1L, -1L, -1L, -1L, -1L, -1L, -1L, -1L, -1L, -1L, -1L, -1L, -1L, -1L, 0xffffffL, 0xffffffL, 0xffffffL, 0xffffffL, 0xffffffL, 0xffffffL, 0xffffffL, 0xffffffL, 0xffffffL, 0xffffffL, 0xffffffL, 0xffffffL, 0xffffffL, 0xffffffL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, -1L, 0x1a1a1aL, -1L, -1L, -1L, -1L, -1L, -1L, -1L, -1L, -1L, -1L, 0x1a1a1aL, -1L, -1L, 0x1a1a1aL, -1L, -1L, -1L, -1L, -1L, -1L, -1L, -1L, -1L, -1L, 0x1a1a1aL, -1L, 0x1a1a1aL, 0x1a1a1aL, -1L, -1L, -1L, -1L, -1L, -1L, -1L, -1L, -1L, -1L, 0x1a1a1aL, 0x1a1a1aL };
static const long lastpix_6[84] = { -1L, 0xf6c48fL, 0xf6c48fL, 0xf6c48fL, -1L, 0x2ec4b6L, 0x2ec4b6L, 0x2ec4b6L, 0x2ec4b6L, 0x2ec4b6L, 0x2ec4b6L, 0x2ec4b6L, 0x2ec4b6L, -1L, 0xffffffL, 0xf6c48fL, 0xf6c48fL, 0xf6c48fL, 0xffffffL, 0x2ec4b6L, 0x2ec4b6L, 0x2ec4b6L, 0x2ec4b6L, 0x2ec4b6L, 0x2ec4b6L, 0x2ec4b6L, 0x2ec4b6L, 0xffffffL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, -1L, 0x1a1a1aL, -1L, -1L, -1L, -1L, -1L, -1L, -1L, -1L, -1L, -1L, 0x1a1a1aL, -1L, -1L, 0x1a1a1aL, -1L, -1L, -1L, -1L, -1L, -1L, -1L, -1L, -1L, -1L, 0x1a1a1aL, -1L, 0x1a1a1aL, 0x1a1a1aL, -1L, -1L, -1L, -1L, -1L, -1L, -1L, -1L, -1L, -1L, 0x1a1a1aL, 0x1a1a1aL };
static const long lastpix_7[25] = { -1L, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, -1L, 0xff5d52L, 0xff5d52L, 0xff5d52L, 0xff5d52L, 0xff5d52L, 0xff5d52L, 0xff5d52L, 0xffffffL, 0xff5d52L, 0xff5d52L, 0xff5d52L, 0xffffffL, 0xffffffL, 0xffffffL, 0xff5d52L, 0xff5d52L, 0xff5d52L, 0xffffffL, 0xff5d52L, 0xff5d52L };
static const long lastpix_8[48] = { 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xe8d27aL, 0xe8d27aL, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L };
static const long lastpix_9[15] = { 0x3f5f9fL, 0x3f5f9fL, 0x3f5f9fL, 0x3f5f9fL, 0x3f5f9fL, 0x5577b8L, 0x5577b8L, 0x5577b8L, 0x5577b8L, 0x5577b8L, 0x3f5f9fL, 0x3f5f9fL, 0x3f5f9fL, 0x3f5f9fL, 0x3f5f9fL };
static const long lastpix_10[88] = { -1L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, -1L, -1L, 0xb07a45L, 0xe8d27aL, 0xe8d27aL, 0xe8d27aL, 0xe8d27aL, 0xb07a45L, -1L, -1L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, -1L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xe8d27aL, 0xe8d27aL, 0xe8d27aL, 0xe8d27aL, 0xe8d27aL, 0xe8d27aL, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xe8d27aL, 0xe8d27aL, 0xe8d27aL, 0xe8d27aL, 0xe8d27aL, 0xe8d27aL, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, -1L, 0x5a5a6eL, -1L, -1L, -1L, -1L, 0x5a5a6eL, -1L };
static const long lastpix_11[112] = { 0xc0392bL, 0xc0392bL, -1L, -1L, -1L, -1L, -1L, -1L, -1L, -1L, -1L, -1L, -1L, -1L, 0xc0392bL, 0xc0392bL, 0xc0392bL, 0xc0392bL, 0xc0392bL, 0xc0392bL, 0xc0392bL, 0xc0392bL, 0xc0392bL, 0xc0392bL, 0xc0392bL, 0xc0392bL, 0xc0392bL, 0xc0392bL, 0xc0392bL, 0xc0392bL, 0xc0392bL, 0xc0392bL, 0xc0392bL, 0x96281bL, 0x96281bL, 0x96281bL, 0x96281bL, 0x96281bL, 0x96281bL, 0x96281bL, 0x96281bL, 0x96281bL, 0x96281bL, 0x96281bL, 0x96281bL, 0x96281bL, 0x96281bL, 0xc0392bL, 0xc0392bL, 0xc0392bL, 0xc0392bL, 0xc0392bL, 0xc0392bL, 0xc0392bL, 0xc0392bL, 0xc0392bL, 0xc0392bL, 0xc0392bL, 0xc0392bL, 0xc0392bL, 0xc0392bL, 0xc0392bL, 0xc0392bL, 0xc0392bL, -1L, 0x1a1a1aL, -1L, -1L, -1L, -1L, -1L, -1L, -1L, -1L, -1L, -1L, -1L, -1L, 0x1a1a1aL, -1L, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, -1L, 0x5a5a6eL, -1L, -1L, -1L, -1L, -1L, -1L, -1L, -1L, -1L, -1L, -1L, -1L, 0x5a5a6eL, -1L };
static const long lastpix_12[66] = { 0x8a5a2bL, 0x8a5a2bL, 0x8a5a2bL, 0x8a5a2bL, 0x8a5a2bL, 0x8a5a2bL, 0x8a5a2bL, 0x3f7cffL, 0xff5d52L, 0x7cf06bL, 0x3f7cffL, 0x8a5a2bL, 0x8a5a2bL, 0x8a5a2bL, 0x8a5a2bL, 0x8a5a2bL, 0x8a5a2bL, 0x8a5a2bL, 0x8a5a2bL, 0xff5d52L, 0x3f7cffL, 0x7cf06bL, 0xff5d52L, 0x8a5a2bL, 0x8a5a2bL, 0x8a5a2bL, 0x8a5a2bL, 0x8a5a2bL, 0x8a5a2bL, 0x8a5a2bL, 0x8a5a2bL, 0x7cf06bL, 0x3f7cffL, 0xff5d52L, 0x3f7cffL, 0x8a5a2bL, 0x8a5a2bL, 0x8a5a2bL, 0x8a5a2bL, 0x8a5a2bL, 0x8a5a2bL, 0x8a5a2bL, 0x8a5a2bL, -1L, -1L, -1L, -1L, 0x8a5a2bL, 0x8a5a2bL, 0x8a5a2bL, 0x8a5a2bL, 0x8a5a2bL, 0x8a5a2bL, 0x8a5a2bL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, -1L, 0x5a5a6eL, -1L, -1L, 0x5a5a6eL, -1L };
static const long lastpix_13[65] = { 0xf5deb3L, 0xf5deb3L, 0xf5deb3L, 0xf5deb3L, 0xf5deb3L, 0xf5deb3L, 0x7fb2e5L, 0xf5deb3L, 0x7fb2e5L, 0xf5deb3L, 0xf5deb3L, 0xf5deb3L, 0xf5deb3L, 0xf5deb3L, 0xf5deb3L, 0xf5deb3L, 0x7fb2e5L, 0xf5deb3L, 0x7fb2e5L, 0xf5deb3L, 0xf5deb3L, 0xf5deb3L, 0xf5deb3L, 0xf5deb3L, 0xf5deb3L, 0xf5deb3L, 0x7fb2e5L, 0xf5deb3L, 0x7fb2e5L, 0xf5deb3L, 0xf5deb3L, 0xf5deb3L, 0xf5deb3L, 0xf5deb3L, 0xf5deb3L, 0xf5deb3L, 0x7fb2e5L, 0xf5deb3L, 0x7fb2e5L, 0xf5deb3L, 0xf5deb3L, 0xf5deb3L, 0xf5deb3L, 0xf5deb3L, 0xf5deb3L, 0xf5deb3L, 0x7fb2e5L, 0xf5deb3L, 0x7fb2e5L, 0xf5deb3L, 0xf5deb3L, 0xf5deb3L, 0xf5deb3L, 0xf5deb3L, 0xf5deb3L, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, -1L, 0x5a5a6eL, -1L, 0x5a5a6eL, -1L };
static const long lastpix_14[84] = { 0xf2f2f2L, 0xf2f2f2L, 0xf2f2f2L, 0xf2f2f2L, 0xf2f2f2L, 0xf2f2f2L, 0xf2f2f2L, 0xf2f2f2L, 0xf2f2f2L, 0xf2f2f2L, 0xf2f2f2L, 0xf2f2f2L, 0x1a1a1aL, 0xf2f2f2L, 0xf2f2f2L, 0xf2f2f2L, 0xf2f2f2L, 0xf2f2f2L, 0xf2f2f2L, 0x1a1a1aL, 0xf2f2f2L, 0xf2f2f2L, 0xf2f2f2L, 0xf2f2f2L, 0xf2f2f2L, 0xf2f2f2L, 0xf2f2f2L, 0xf2f2f2L, 0xb8b8b8L, 0xb8b8b8L, 0xb8b8b8L, 0xb8b8b8L, 0xb8b8b8L, 0xb8b8b8L, 0xb8b8b8L, 0xf2f2f2L, 0xf2f2f2L, 0xf2f2f2L, 0xf2f2f2L, 0xf2f2f2L, 0xf2f2f2L, 0xf2f2f2L, 0xf2f2f2L, 0xf2f2f2L, 0xf2f2f2L, 0xf2f2f2L, 0xf2f2f2L, 0x1a1a1aL, 0xf2f2f2L, 0xf2f2f2L, 0xf2f2f2L, 0xf2f2f2L, 0xf2f2f2L, 0xf2f2f2L, 0x1a1a1aL, 0xf2f2f2L, 0xf2f2f2L, 0xf2f2f2L, 0xf2f2f2L, 0xf2f2f2L, 0xf2f2f2L, 0xf2f2f2L, 0xf2f2f2L, 0xf2f2f2L, 0xf2f2f2L, 0xf2f2f2L, 0xf2f2f2L, 0xf2f2f2L, 0xf2f2f2L, 0xf2f2f2L, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, -1L, 0x5a5a6eL, -1L, -1L, -1L, 0x5a5a6eL, -1L };
static const long lastpix_15[80] = { 0x5a6670L, 0x5a6670L, 0x5a6670L, 0x5a6670L, 0x5a6670L, 0x5a6670L, 0x5a6670L, 0x5a6670L, 0x5a6670L, 0x3d4650L, 0x3d4650L, 0x3d4650L, 0x3d4650L, 0x3d4650L, 0x3d4650L, 0x5a6670L, 0x5a6670L, 0x3d4650L, 0x5a6670L, 0x5a6670L, 0x5a6670L, 0x5a6670L, 0x3d4650L, 0x5a6670L, 0x5a6670L, 0x3d4650L, 0x5a6670L, 0xd4a017L, 0xd4a017L, 0x5a6670L, 0x3d4650L, 0x5a6670L, 0x5a6670L, 0x3d4650L, 0x5a6670L, 0xd4a017L, 0xd4a017L, 0x5a6670L, 0x3d4650L, 0x5a6670L, 0x5a6670L, 0x3d4650L, 0x5a6670L, 0x5a6670L, 0x5a6670L, 0x5a6670L, 0x3d4650L, 0x5a6670L, 0x5a6670L, 0x3d4650L, 0x3d4650L, 0x3d4650L, 0x3d4650L, 0x3d4650L, 0x3d4650L, 0x5a6670L, 0x5a6670L, 0x5a6670L, 0x5a6670L, 0x5a6670L, 0x5a6670L, 0x5a6670L, 0x5a6670L, 0x5a6670L, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, -1L, 0x5a5a6eL, -1L, -1L, -1L, -1L, 0x5a5a6eL, -1L };
static const long lastpix_16[110] = { 0x2b2233L, 0x2b2233L, 0x2b2233L, 0x2b2233L, 0x2b2233L, 0x2b2233L, 0x2b2233L, 0x2b2233L, 0x2b2233L, 0x2b2233L, 0x2b2233L, 0x2b2233L, 0x2b2233L, 0x2b2233L, 0x2b2233L, 0x2b2233L, 0x2b2233L, 0x2b2233L, 0x2b2233L, 0x2b2233L, 0x2b2233L, 0xd4a017L, 0x2b2233L, 0x2b2233L, 0x2b2233L, 0x2b2233L, 0x2b2233L, 0x2b2233L, 0xd4a017L, 0x2b2233L, 0x2b2233L, 0x2b2233L, 0x2b2233L, 0x2b2233L, 0x2b2233L, 0x2b2233L, 0x2b2233L, 0x2b2233L, 0x2b2233L, 0x2b2233L, 0xffffffL, 0x1a1a1aL, 0xffffffL, 0x1a1a1aL, 0xffffffL, 0xffffffL, 0x1a1a1aL, 0xffffffL, 0x1a1a1aL, 0xffffffL, 0x2b2233L, 0x2b2233L, 0x2b2233L, 0x2b2233L, 0x2b2233L, 0x2b2233L, 0x2b2233L, 0x2b2233L, 0x2b2233L, 0x2b2233L, 0x2b2233L, 0x2b2233L, 0x2b2233L, 0x2b2233L, 0x2b2233L, 0x2b2233L, 0x2b2233L, 0x2b2233L, 0x2b2233L, 0x2b2233L, 0x2b2233L, 0x2b2233L, 0x2b2233L, 0x2b2233L, 0x2b2233L, 0x2b2233L, 0x2b2233L, 0x2b2233L, 0x2b2233L, 0x2b2233L, 0x2b2233L, 0x2b2233L, -1L, -1L, -1L, -1L, -1L, -1L, 0x2b2233L, 0x2b2233L, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, -1L, 0x5a5a6eL, -1L, -1L, -1L, -1L, -1L, -1L, 0x5a5a6eL, -1L };
static const long lastpix_17[153] = { -1L, 0xff5d52L, 0xff5d52L, -1L, -1L, 0x3f7cffL, 0x3f7cffL, -1L, -1L, 0xff5d52L, 0xff5d52L, 0xff5d52L, 0xff5d52L, 0x3f7cffL, 0x3f7cffL, 0x3f7cffL, 0x3f7cffL, -1L, 0xff5d52L, 0xff5d52L, 0xff5d52L, 0xff5d52L, 0x3f7cffL, 0x3f7cffL, 0x3f7cffL, 0x3f7cffL, -1L, -1L, 0xff5d52L, 0xff5d52L, 0xffe14dL, 0xffe14dL, 0x3f7cffL, 0x3f7cffL, -1L, -1L, -1L, -1L, 0xffe14dL, 0xffe14dL, 0xffe14dL, 0xffe14dL, -1L, -1L, -1L, -1L, -1L, 0xffe14dL, 0xffe14dL, 0xffe14dL, 0xffe14dL, -1L, -1L, -1L, -1L, -1L, -1L, 0x1a1a1aL, 0xffe14dL, 0x1a1a1aL, -1L, -1L, -1L, -1L, -1L, -1L, 0x1a1a1aL, -1L, 0x1a1a1aL, -1L, -1L, -1L, -1L, -1L, -1L, -1L, 0x1a1a1aL, -1L, -1L, -1L, -1L, -1L, -1L, -1L, -1L, 0x1a1a1aL, -1L, -1L, -1L, -1L, -1L, -1L, -1L, -1L, 0x1a1a1aL, -1L, -1L, -1L, -1L, -1L, -1L, -1L, -1L, 0x1a1a1aL, -1L, -1L, -1L, -1L, -1L, -1L, -1L, -1L, 0x1a1a1aL, -1L, -1L, -1L, -1L, -1L, -1L, -1L, -1L, 0x1a1a1aL, -1L, -1L, -1L, -1L, -1L, -1L, -1L, -1L, 0x1a1a1aL, -1L, -1L, -1L, -1L, -1L, -1L, -1L, -1L, 0x1a1a1aL, -1L, -1L, -1L, -1L, -1L, -1L, -1L, -1L, 0x1a1a1aL, -1L, -1L, -1L, -1L };
static const long lastpix_18[36] = { -1L, 0xffd23fL, 0xffd23fL, 0xffd23fL, 0xffd23fL, -1L, 0xffd23fL, 0xb8860bL, 0xb8860bL, 0xb8860bL, 0xb8860bL, 0xffd23fL, 0xffd23fL, 0xffd23fL, 0xffd23fL, 0xffd23fL, 0xffd23fL, 0xffd23fL, 0xb8860bL, 0xffd23fL, 0xffd23fL, 0xffd23fL, 0xffd23fL, 0xb8860bL, 0xffd23fL, 0xb8860bL, 0xb8860bL, 0xb8860bL, 0xb8860bL, 0xffd23fL, 0xffd23fL, 0xffd23fL, 0xffd23fL, 0xffd23fL, 0xffd23fL, 0xffd23fL };
static const long lastpix_19[10] = { 0xff5d52L, 0xff5d52L, 0xff5d52L, 0xff5d52L, 0xff5d52L, 0xb8322aL, 0xff5d52L, 0xff5d52L, 0xff5d52L, 0xb8322aL };
static const long lastpix_20[16] = { -1L, 0x1a1a1aL, 0x1a1a1aL, -1L, 0x8a5a2bL, 0x8a5a2bL, 0x8a5a2bL, 0x8a5a2bL, 0x8a5a2bL, 0x8a5a2bL, 0x8a5a2bL, 0x8a5a2bL, 0x8a5a2bL, 0x8a5a2bL, 0x8a5a2bL, 0x8a5a2bL };
static const long lastpix_21[63] = { -1L, 0xffe14dL, -1L, -1L, 0xffe14dL, -1L, -1L, 0xffe14dL, -1L, -1L, 0xffffffL, -1L, -1L, 0xffffffL, -1L, -1L, 0xffffffL, -1L, 0xff9fc7L, 0xff9fc7L, 0xff9fc7L, 0xff9fc7L, 0xff9fc7L, 0xff9fc7L, 0xff9fc7L, 0xff9fc7L, 0xff9fc7L, 0xffffffL, 0xffffffL, 0xffffffL, 0xffffffL, 0xffffffL, 0xffffffL, 0xffffffL, 0xffffffL, 0xffffffL, 0xff9fc7L, 0xff9fc7L, 0xff5d52L, 0xff9fc7L, 0xff9fc7L, 0xff9fc7L, 0xff5d52L, 0xff9fc7L, 0xff9fc7L, 0xffffffL, 0xffffffL, 0xffffffL, 0xffffffL, 0xffffffL, 0xffffffL, 0xffffffL, 0xffffffL, 0xffffffL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL };
static const long lastpix_22[80] = { -1L, -1L, -1L, -1L, -1L, -1L, 0xfff4fbL, 0xfff4fbL, -1L, -1L, -1L, -1L, -1L, -1L, -1L, 0xfff4fbL, 0xfff4fbL, 0xfff4fbL, 0xfff4fbL, -1L, -1L, -1L, -1L, -1L, -1L, 0xfff4fbL, 0xfff4fbL, 0x1a1a1aL, 0xfff4fbL, 0x2a1d3aL, 0xfff4fbL, 0xfff4fbL, -1L, -1L, -1L, 0xff4fa3L, 0xfff4fbL, 0xfff4fbL, 0xfff4fbL, -1L, 0xfff4fbL, 0xfff4fbL, 0xe3c9dcL, 0xfff4fbL, 0xfff4fbL, 0xfff4fbL, 0xfff4fbL, 0xfff4fbL, -1L, -1L, -1L, -1L, 0xfff4fbL, 0xfff4fbL, 0xfff4fbL, 0xfff4fbL, 0xfff4fbL, 0xfff4fbL, -1L, -1L, -1L, -1L, 0xe3c9dcL, -1L, -1L, -1L, -1L, 0xe3c9dcL, -1L, -1L, -1L, 0xfff4fbL, 0xfff4fbL, -1L, -1L, -1L, 0xfff4fbL, 0xfff4fbL, -1L, -1L };
static const long lastpix_23[80] = { -1L, -1L, -1L, -1L, -1L, -1L, 0xfff4fbL, 0xfff4fbL, -1L, -1L, -1L, -1L, -1L, -1L, -1L, 0xfff4fbL, 0xfff4fbL, 0xfff4fbL, 0xfff4fbL, -1L, -1L, -1L, -1L, -1L, -1L, 0xfff4fbL, 0xfff4fbL, 0x1a1a1aL, 0xfff4fbL, 0x2a1d3aL, 0xfff4fbL, 0xfff4fbL, -1L, -1L, -1L, 0xff4fa3L, 0xfff4fbL, 0xfff4fbL, 0xfff4fbL, -1L, 0xfff4fbL, 0xfff4fbL, 0xe3c9dcL, 0xfff4fbL, 0xfff4fbL, 0xfff4fbL, 0xfff4fbL, 0xfff4fbL, -1L, -1L, -1L, -1L, 0xfff4fbL, 0xfff4fbL, 0xfff4fbL, 0xfff4fbL, 0xfff4fbL, 0xfff4fbL, -1L, -1L, -1L, -1L, -1L, 0xe3c9dcL, -1L, -1L, 0xe3c9dcL, -1L, -1L, -1L, -1L, -1L, 0xfff4fbL, 0xfff4fbL, -1L, 0xfff4fbL, 0xfff4fbL, -1L, -1L, -1L };
static const long lastpix_24[80] = { -1L, -1L, -1L, -1L, -1L, -1L, 0xfff4fbL, 0xfff4fbL, -1L, -1L, -1L, -1L, -1L, -1L, -1L, 0xfff4fbL, 0xfff4fbL, 0xfff4fbL, 0xfff4fbL, -1L, -1L, -1L, -1L, -1L, -1L, 0xfff4fbL, 0xfff4fbL, 0x1a1a1aL, 0xfff4fbL, 0x2a1d3aL, -1L, -1L, -1L, -1L, -1L, 0xff4fa3L, 0xfff4fbL, 0xfff4fbL, 0xfff4fbL, -1L, 0xfff4fbL, 0xfff4fbL, -1L, -1L, 0xfff4fbL, 0xfff4fbL, 0xfff4fbL, 0xfff4fbL, -1L, -1L, 0xfff4fbL, 0xfff4fbL, 0xe3c9dcL, 0xfff4fbL, 0xfff4fbL, 0xfff4fbL, 0xfff4fbL, 0xfff4fbL, -1L, -1L, -1L, -1L, 0xfff4fbL, 0xfff4fbL, 0xfff4fbL, 0xfff4fbL, 0xfff4fbL, 0xfff4fbL, -1L, -1L, -1L, 0xfff4fbL, 0xfff4fbL, 0xfff4fbL, 0xfff4fbL, 0xfff4fbL, -1L, 0xfff4fbL, 0xfff4fbL, -1L };
static const long lastpix_25[49] = { -1L, 0xfff4fbL, 0xfff4fbL, 0xfff4fbL, 0xfff4fbL, 0xfff4fbL, -1L, 0xfff4fbL, 0xfff4fbL, 0x1a1a1aL, 0xfff4fbL, 0x1a1a1aL, 0xfff4fbL, 0xfff4fbL, -1L, 0xfff4fbL, 0xfff4fbL, 0x2a1d3aL, 0xfff4fbL, 0xfff4fbL, -1L, -1L, -1L, 0xff4fa3L, 0xff4fa3L, 0xff4fa3L, -1L, -1L, -1L, 0xfff4fbL, 0xfff4fbL, 0xfff4fbL, 0xfff4fbL, 0xfff4fbL, -1L, -1L, 0xfff4fbL, -1L, -1L, -1L, 0xfff4fbL, -1L, 0xfff4fbL, 0xfff4fbL, -1L, -1L, -1L, 0xfff4fbL, 0xfff4fbL };
static const long lastpix_26[80] = { -1L, -1L, -1L, -1L, -1L, 0x8f7a58L, 0xb9a27eL, 0xb9a27eL, -1L, -1L, -1L, -1L, -1L, -1L, 0xb9a27eL, 0xb9a27eL, 0xb9a27eL, 0xb9a27eL, 0xb9a27eL, -1L, -1L, -1L, -1L, -1L, 0x8f7a58L, 0xb9a27eL, 0xb9a27eL, 0x1a1a1aL, 0xb9a27eL, 0x2a1d3aL, 0x8f7a58L, 0xb9a27eL, -1L, -1L, 0x3f7cffL, 0xb9a27eL, 0xb9a27eL, 0xb9a27eL, 0x8f7a58L, -1L, 0xb9a27eL, 0xb9a27eL, 0x8f7a58L, 0xb9a27eL, 0xb9a27eL, 0xb9a27eL, 0xb9a27eL, 0xb9a27eL, 0x8f7a58L, -1L, -1L, 0x8f7a58L, 0xb9a27eL, 0xb9a27eL, 0xb9a27eL, 0xb9a27eL, 0xb9a27eL, 0xb9a27eL, 0x8f7a58L, -1L, -1L, 0x8f7a58L, 0x8f7a58L, -1L, -1L, -1L, -1L, 0x8f7a58L, 0x8f7a58L, -1L, -1L, 0xb9a27eL, 0xb9a27eL, -1L, -1L, -1L, 0xb9a27eL, 0xb9a27eL, -1L, -1L };
static const long lastpix_27[80] = { -1L, -1L, -1L, -1L, -1L, 0x8f7a58L, 0xb9a27eL, 0xb9a27eL, -1L, -1L, -1L, -1L, -1L, -1L, 0xb9a27eL, 0xb9a27eL, 0xb9a27eL, 0xb9a27eL, 0xb9a27eL, -1L, -1L, -1L, -1L, -1L, 0x8f7a58L, 0xb9a27eL, 0xb9a27eL, 0x1a1a1aL, 0xb9a27eL, 0x2a1d3aL, 0x8f7a58L, 0xb9a27eL, -1L, -1L, 0x3f7cffL, 0xb9a27eL, 0xb9a27eL, 0xb9a27eL, 0x8f7a58L, -1L, 0xb9a27eL, 0xb9a27eL, 0x8f7a58L, 0xb9a27eL, 0xb9a27eL, 0xb9a27eL, 0xb9a27eL, 0xb9a27eL, 0x8f7a58L, -1L, -1L, 0x8f7a58L, 0xb9a27eL, 0xb9a27eL, 0xb9a27eL, 0xb9a27eL, 0xb9a27eL, 0xb9a27eL, 0x8f7a58L, -1L, -1L, -1L, 0x8f7a58L, 0x8f7a58L, -1L, -1L, 0x8f7a58L, 0x8f7a58L, -1L, -1L, -1L, -1L, 0xb9a27eL, 0xb9a27eL, -1L, 0xb9a27eL, 0xb9a27eL, -1L, -1L, -1L };
static const long lastpix_28[80] = { -1L, -1L, -1L, -1L, -1L, 0x8f7a58L, 0xb9a27eL, 0xb9a27eL, -1L, -1L, -1L, -1L, -1L, -1L, 0xb9a27eL, 0xb9a27eL, 0xb9a27eL, 0xb9a27eL, 0xb9a27eL, -1L, -1L, -1L, -1L, -1L, 0x8f7a58L, 0xb9a27eL, 0xb9a27eL, 0x1a1a1aL, 0xb9a27eL, 0x2a1d3aL, -1L, -1L, -1L, -1L, 0x3f7cffL, 0xb9a27eL, 0xb9a27eL, 0xb9a27eL, 0x8f7a58L, -1L, 0x8f7a58L, 0xb9a27eL, -1L, 0xb9a27eL, 0xb9a27eL, 0xb9a27eL, 0xb9a27eL, 0xb9a27eL, 0x8f7a58L, -1L, 0xb9a27eL, 0xb9a27eL, 0x8f7a58L, 0xb9a27eL, 0xb9a27eL, 0xb9a27eL, 0xb9a27eL, 0xb9a27eL, 0x8f7a58L, -1L, -1L, 0x8f7a58L, 0xb9a27eL, 0xb9a27eL, 0xb9a27eL, 0xb9a27eL, 0xb9a27eL, 0xb9a27eL, 0x8f7a58L, -1L, -1L, 0xb9a27eL, 0xb9a27eL, 0xb9a27eL, 0xb9a27eL, 0xb9a27eL, -1L, 0xb9a27eL, 0xb9a27eL, -1L };
static const long lastpix_29[49] = { 0x8f7a58L, 0xb9a27eL, 0xb9a27eL, 0xb9a27eL, 0xb9a27eL, 0xb9a27eL, 0x8f7a58L, 0xb9a27eL, 0xb9a27eL, 0x1a1a1aL, 0xb9a27eL, 0x1a1a1aL, 0xb9a27eL, 0xb9a27eL, 0x8f7a58L, 0xb9a27eL, 0xb9a27eL, 0x2a1d3aL, 0xb9a27eL, 0xb9a27eL, 0x8f7a58L, -1L, 0x8f7a58L, 0x3f7cffL, 0x3f7cffL, 0x3f7cffL, 0x8f7a58L, -1L, 0x8f7a58L, 0xb9a27eL, 0xb9a27eL, 0xb9a27eL, 0xb9a27eL, 0xb9a27eL, 0x8f7a58L, -1L, 0xb9a27eL, -1L, -1L, -1L, 0xb9a27eL, -1L, 0xb9a27eL, 0xb9a27eL, -1L, -1L, -1L, 0xb9a27eL, 0xb9a27eL };
#define LASTFIGURER 30
static const Lastfigur lastfigurer[LASTFIGURER] = {
	{ "resv\212ska", 6, 8, -12, 0, lastpix_0 },
	{ "st\212dvagn", 7, 10, 8, 0, lastpix_1 },
	{ "verktygsl\214da", 5, 4, 4, 6, lastpix_2 },
	{ "pizza", 7, 4, -1, 14, lastpix_3 },
	{ "paket", 8, 11, 6, 0, lastpix_4 },
	{ "b\214r", 14, 6, 5, 4, lastpix_5 },
	{ "b\214rP", 14, 6, 5, 4, lastpix_6 },
	{ "v\212ska", 5, 5, 4, 0, lastpix_7 },
	{ "flyttl\214da", 8, 6, 2, 9, lastpix_8 },
	{ "filtar", 5, 3, -2, 18, lastpix_9 },
	{ "kartonger", 8, 11, 4, 0, lastpix_10 },
	{ "soffa", 16, 7, 4, 0, lastpix_11 },
	{ "hylla", 6, 11, 4, 0, lastpix_12 },
	{ "madrass", 5, 13, 4, 0, lastpix_13 },
	{ "kyl", 7, 12, 4, 0, lastpix_14 },
	{ "kassaskap", 8, 10, 4, 0, lastpix_15 },
	{ "piano", 10, 11, 4, 0, lastpix_16 },
	{ "ballonger", 9, 17, 1, 9, lastpix_17 },
	{ "guld", 6, 6, 3, 7, lastpix_18 },
	{ "ryggs\212ck", 2, 5, -7, 11, lastpix_19 },
	{ "portf\232lj", 4, 4, 2, 6, lastpix_20 },
	{ "t\214rta", 9, 7, 3, 9, lastpix_21 },
	{ "pudel", 10, 8, 7, 0, lastpix_22 },
	{ "pudel2", 10, 8, 7, 0, lastpix_23 },
	{ "pudelS", 10, 8, 6, 0, lastpix_24 },
	{ "pudelF", 7, 7, 0, 0, lastpix_25 },
	{ "ragg", 10, 8, 7, 0, lastpix_26 },
	{ "ragg2", 10, 8, 7, 0, lastpix_27 },
	{ "raggS", 10, 8, 6, 0, lastpix_28 },
	{ "raggF", 7, 7, 0, 0, lastpix_29 },
};

/* glimtarna per tema: samma format som lastfigurerna, utan kontur */
static const long glimtpix_0[56] = { -1L, -1L, -1L, -1L, -1L, -1L, 0x1a1a1aL, 0x1a1a1aL, -1L, -1L, -1L, -1L, -1L, 0x1a1a1aL, 0xffe14dL, 0x1a1a1aL, -1L, -1L, -1L, -1L, -1L, -1L, 0x1a1a1aL, 0x1a1a1aL, -1L, -1L, 0x409991L, 0x409991L, 0x409991L, 0x409991L, 0x409991L, -1L, 0x409991L, 0x409991L, 0x409991L, 0x409991L, 0x409991L, 0x409991L, 0x409991L, -1L, -1L, -1L, -1L, 0x9aa3adL, 0x9aa3adL, -1L, -1L, -1L, -1L, -1L, 0x9aa3adL, 0x9aa3adL, 0x9aa3adL, 0x9aa3adL, -1L, -1L };
static const long glimtpix_1[56] = { -1L, 0x3a3f48L, 0x3a3f48L, 0x3a3f48L, 0x3a3f48L, 0x3a3f48L, 0x3a3f48L, -1L, -1L, 0x3a3f48L, 0x38d9a9L, 0x38d9a9L, 0x38d9a9L, 0x38d9a9L, 0x3a3f48L, -1L, -1L, 0x3a3f48L, 0x38d9a9L, 0xffffffL, 0x38d9a9L, 0x38d9a9L, 0x3a3f48L, -1L, -1L, 0x3a3f48L, 0x38d9a9L, 0x38d9a9L, 0x38d9a9L, 0x38d9a9L, 0x3a3f48L, -1L, -1L, 0x3a3f48L, 0x3a3f48L, 0x3a3f48L, 0x3a3f48L, 0x3a3f48L, 0x3a3f48L, -1L, -1L, -1L, -1L, 0x3a3f48L, 0x3a3f48L, -1L, -1L, -1L, -1L, 0x3a3f48L, 0x3a3f48L, 0x3a3f48L, 0x3a3f48L, 0x3a3f48L, 0x3a3f48L, -1L };
static const long glimtpix_2[48] = { 0xff5d52L, 0xff5d52L, 0xffe14dL, 0xffe14dL, 0x3f7cffL, 0x3f7cffL, -1L, -1L, 0xff5d52L, 0xff5d52L, 0xffe14dL, 0xffe14dL, 0x3f7cffL, 0x3f7cffL, -1L, -1L, 0xff4fa3L, 0xff4fa3L, 0x7cf06bL, 0x7cf06bL, 0xff9f1cL, 0xff9f1cL, -1L, -1L, 0xff4fa3L, 0xff4fa3L, 0x7cf06bL, 0x7cf06bL, 0xff9f1cL, 0xff9f1cL, -1L, -1L, -1L, 0x1a1a1aL, -1L, -1L, 0x1a1a1aL, -1L, -1L, -1L, 0x1a1a1aL, -1L, -1L, -1L, -1L, 0x1a1a1aL, -1L, -1L };
static const long glimtpix_3[56] = { 0x6b4a2bL, 0x6b4a2bL, 0x6b4a2bL, 0x6b4a2bL, 0x6b4a2bL, 0x6b4a2bL, 0x6b4a2bL, 0x6b4a2bL, 0x8a2a2aL, 0x2f5d3aL, 0xc0392bL, 0x6b4a2bL, 0x8a2a2aL, 0xd4a017L, 0x2f5d3aL, 0x6b4a2bL, 0x6b4a2bL, 0x6b4a2bL, 0x6b4a2bL, 0x6b4a2bL, 0x6b4a2bL, 0x6b4a2bL, 0x6b4a2bL, 0x6b4a2bL, 0xd4a017L, 0x8a2a2aL, 0x6b4a2bL, 0x2f5d3aL, 0xc0392bL, 0x8a2a2aL, 0x6b4a2bL, 0xd4a017L, 0x6b4a2bL, 0x6b4a2bL, 0x6b4a2bL, 0x6b4a2bL, 0x6b4a2bL, 0x6b4a2bL, 0x6b4a2bL, 0x6b4a2bL, 0x8a2a2aL, 0xc0392bL, 0x2f5d3aL, 0x6b4a2bL, 0xd4a017L, 0x8a2a2aL, 0x2f5d3aL, 0xc0392bL, 0x6b4a2bL, 0x6b4a2bL, 0x6b4a2bL, 0x6b4a2bL, 0x6b4a2bL, 0x6b4a2bL, 0x6b4a2bL, 0x6b4a2bL };
static const long glimtpix_4[72] = { 0xc81e3aL, 0xc81e3aL, 0xc81e3aL, 0xc81e3aL, 0xc81e3aL, 0xc81e3aL, -1L, -1L, 0xc81e3aL, 0xffffffL, 0xffffffL, 0xffffffL, 0xffffffL, 0xc81e3aL, -1L, -1L, 0xc81e3aL, 0xc81e3aL, 0xc81e3aL, 0xc81e3aL, 0xc81e3aL, 0xc81e3aL, -1L, -1L, -1L, -1L, -1L, -1L, -1L, -1L, -1L, -1L, -1L, -1L, -1L, 0x1a1a1aL, -1L, -1L, -1L, -1L, -1L, -1L, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, -1L, -1L, -1L, -1L, -1L, -1L, 0x1a1a1aL, -1L, -1L, -1L, -1L, -1L, -1L, -1L, 0x1a1a1aL, -1L, -1L, -1L, -1L, -1L, -1L, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, -1L, -1L, -1L };
static const long glimtpix_5[56] = { 0xbfeaffL, 0xbfeaffL, 0xbfeaffL, 0xbfeaffL, 0xbfeaffL, 0xbfeaffL, 0xbfeaffL, 0xbfeaffL, 0xbfeaffL, 0xffffffL, 0xbfeaffL, 0xbfeaffL, 0xbfeaffL, 0xbfeaffL, 0xffffffL, 0xbfeaffL, 0xbfeaffL, 0xbfeaffL, 0xbfeaffL, 0xbfeaffL, 0xbfeaffL, 0xbfeaffL, 0xbfeaffL, 0xbfeaffL, 0xbfeaffL, 0xbfeaffL, 0xbfeaffL, 0xbfeaffL, 0xbfeaffL, 0xbfeaffL, 0xbfeaffL, 0xbfeaffL, -1L, -1L, -1L, -1L, -1L, -1L, -1L, -1L, -1L, 0xff4fa3L, 0xff4fa3L, 0xff4fa3L, 0xff4fa3L, 0xff4fa3L, 0xff4fa3L, -1L, -1L, 0x1a1a1aL, -1L, -1L, -1L, -1L, 0x1a1a1aL, -1L };
static const long glimtpix_6[56] = { 0x2b2f36L, 0x2b2f36L, 0x2b2f36L, 0x2b2f36L, 0x2b2f36L, 0x2b2f36L, 0x2b2f36L, 0x2b2f36L, 0x2b2f36L, 0x7cf06bL, 0x2b2f36L, 0xffb000L, 0x2b2f36L, 0x7cf06bL, 0x2b2f36L, 0x2b2f36L, 0x2b2f36L, 0x2b2f36L, 0x2b2f36L, 0x2b2f36L, 0x2b2f36L, 0x2b2f36L, 0x2b2f36L, 0x2b2f36L, 0x2b2f36L, 0x7cf06bL, 0x2b2f36L, 0x7cf06bL, 0x2b2f36L, 0xffb000L, 0x2b2f36L, 0x2b2f36L, 0x2b2f36L, 0x2b2f36L, 0x2b2f36L, 0x2b2f36L, 0x2b2f36L, 0x2b2f36L, 0x2b2f36L, 0x2b2f36L, 0x2b2f36L, 0xffb000L, 0x2b2f36L, 0x7cf06bL, 0x2b2f36L, 0x7cf06bL, 0x2b2f36L, 0x2b2f36L, 0x2b2f36L, 0x2b2f36L, 0x2b2f36L, 0x2b2f36L, 0x2b2f36L, 0x2b2f36L, 0x2b2f36L, 0x2b2f36L };
static const long glimtpix_7[48] = { -1L, -1L, 0xffffffL, -1L, -1L, 0xffffffL, -1L, -1L, -1L, 0xffffffL, -1L, -1L, 0xffffffL, -1L, -1L, -1L, -1L, -1L, 0xa64eb3L, 0xa64eb3L, 0xa64eb3L, 0xa64eb3L, -1L, -1L, -1L, 0xa64eb3L, 0xa64eb3L, 0xa64eb3L, 0xa64eb3L, 0xa64eb3L, 0xa64eb3L, -1L, -1L, 0xa64eb3L, 0xbfeaffL, 0xbfeaffL, 0xbfeaffL, 0xbfeaffL, 0xa64eb3L, -1L, -1L, 0xa64eb3L, 0xa64eb3L, 0xa64eb3L, 0xa64eb3L, 0xa64eb3L, 0xa64eb3L, -1L };
static const long glimtpix_8[56] = { -1L, 0xd4a017L, 0xd4a017L, 0xd4a017L, 0xd4a017L, -1L, -1L, -1L, 0xd4a017L, 0x5a4a20L, 0x5a4a20L, 0x5a4a20L, 0x5a4a20L, 0xd4a017L, -1L, -1L, 0xd4a017L, 0x5a4a20L, 0xd4a017L, 0xd4a017L, 0x5a4a20L, 0xd4a017L, -1L, -1L, 0xd4a017L, 0x5a4a20L, 0x5a4a20L, 0x5a4a20L, 0x5a4a20L, 0xd4a017L, -1L, -1L, -1L, 0xd4a017L, 0xd4a017L, 0xd4a017L, 0xd4a017L, -1L, -1L, -1L, 0xe8e2d0L, 0xe8e2d0L, 0xe8e2d0L, 0xe8e2d0L, 0xe8e2d0L, 0xe8e2d0L, 0xe8e2d0L, 0xe8e2d0L, 0x8a6a46L, 0x8a6a46L, 0x8a6a46L, 0x8a6a46L, 0x8a6a46L, 0x8a6a46L, 0x8a6a46L, 0x8a6a46L };
static const long glimtpix_9[56] = { -1L, -1L, 0x1a1a1aL, 0x1a1a1aL, -1L, -1L, -1L, -1L, -1L, -1L, 0x38d9a9L, 0x38d9a9L, -1L, -1L, -1L, -1L, -1L, -1L, 0x38d9a9L, 0x38d9a9L, -1L, -1L, 0x1a1a1aL, -1L, -1L, 0x38d9a9L, 0xffffffL, 0x38d9a9L, 0x38d9a9L, -1L, 0x38d9a9L, -1L, 0x38d9a9L, 0x38d9a9L, 0x38d9a9L, 0x38d9a9L, 0x38d9a9L, 0x38d9a9L, 0x38d9a9L, 0x38d9a9L, 0xd4d0c8L, 0xd4d0c8L, 0xd4d0c8L, 0xd4d0c8L, 0xd4d0c8L, 0xd4d0c8L, 0xd4d0c8L, 0xd4d0c8L, 0x1a1a1aL, -1L, -1L, -1L, -1L, -1L, -1L, 0x1a1a1aL };
static const long glimtpix_10[56] = { -1L, 0x3a3f48L, 0x3a3f48L, 0x3a3f48L, 0x3a3f48L, -1L, -1L, -1L, -1L, 0x3a3f48L, 0x9aa3adL, 0x9aa3adL, 0x3a3f48L, -1L, -1L, -1L, -1L, 0x3a3f48L, 0x3a3f48L, 0x3a3f48L, 0x3a3f48L, -1L, -1L, -1L, -1L, -1L, 0x8a5a2bL, 0x8a5a2bL, -1L, 0xffffffL, 0xffffffL, -1L, -1L, 0x8a5a2bL, 0x8a5a2bL, 0x8a5a2bL, 0x8a5a2bL, 0xffffffL, -1L, -1L, -1L, 0x8a5a2bL, 0x8a5a2bL, 0x8a5a2bL, 0x8a5a2bL, -1L, -1L, -1L, 0xbd6659L, 0xbd6659L, 0xbd6659L, 0xbd6659L, 0xbd6659L, 0xbd6659L, 0xbd6659L, 0xbd6659L };
static const long glimtpix_11[56] = { -1L, 0x2b2f36L, 0x2b2f36L, 0x2b2f36L, 0x2b2f36L, 0x2b2f36L, -1L, -1L, -1L, 0x2b2f36L, 0x6fa8ffL, 0x6fa8ffL, 0x6fa8ffL, 0x2b2f36L, -1L, -1L, -1L, 0x2b2f36L, 0x6fa8ffL, 0x6fa8ffL, 0x6fa8ffL, 0x2b2f36L, -1L, -1L, -1L, 0x2b2f36L, 0x2b2f36L, 0x2b2f36L, 0x2b2f36L, 0x2b2f36L, -1L, -1L, -1L, -1L, -1L, -1L, -1L, -1L, -1L, -1L, 0xc0392bL, 0xc0392bL, 0xc0392bL, 0xc0392bL, 0xc0392bL, 0xc0392bL, 0xc0392bL, 0xc0392bL, 0xc0392bL, -1L, 0xc0392bL, 0xc0392bL, 0xc0392bL, 0xc0392bL, -1L, 0xc0392bL };
static const long glimtpix_12[40] = { -1L, -1L, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, -1L, -1L, -1L, 0x1a1a1aL, 0x5b8fb9L, 0x5b8fb9L, 0x5b8fb9L, 0x5b8fb9L, 0x1a1a1aL, -1L, 0x5b8fb9L, 0x5b8fb9L, 0x5b8fb9L, 0x5b8fb9L, 0x5b8fb9L, 0x5b8fb9L, 0x5b8fb9L, 0x5b8fb9L, 0x5b8fb9L, 0xff5d52L, 0x5b8fb9L, 0x5b8fb9L, 0x5b8fb9L, 0x5b8fb9L, 0xff5d52L, 0x5b8fb9L, -1L, 0x1a1a1aL, -1L, -1L, -1L, -1L, 0x1a1a1aL, -1L };
static const long glimtpix_13[48] = { 0xb07a45L, 0xb07a45L, 0xb07a45L, -1L, 0xb07a45L, 0xb07a45L, 0xb07a45L, -1L, 0xb07a45L, 0xe8d27aL, 0xb07a45L, -1L, 0xb07a45L, 0xe8d27aL, 0xb07a45L, -1L, 0xb07a45L, 0xb07a45L, 0xb07a45L, -1L, 0xb07a45L, 0xb07a45L, 0xb07a45L, -1L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, -1L, 0xb07a45L, 0xb07a45L, 0xe8d27aL, 0xb07a45L, 0xb07a45L, 0xe8d27aL, 0xb07a45L, -1L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, 0xb07a45L, -1L };
static const long glimtpix_14[40] = { 0xffd23fL, 0xffd23fL, 0xffd23fL, 0xffd23fL, 0xffd23fL, 0xffd23fL, 0xffd23fL, 0xffd23fL, 0xffd23fL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0x1a1a1aL, 0xffd23fL, 0xffd23fL, 0xffd23fL, 0xffd23fL, 0xffd23fL, 0xffd23fL, 0xffd23fL, 0xffd23fL, 0xffd23fL, -1L, -1L, -1L, 0x1a1a1aL, 0x1a1a1aL, -1L, -1L, -1L, -1L, -1L, -1L, 0x1a1a1aL, 0x1a1a1aL, -1L, -1L, -1L };
static const long glimtpix_15[40] = { -1L, -1L, 0x389a5cL, 0x389a5cL, -1L, -1L, -1L, -1L, -1L, 0x389a5cL, 0x389a5cL, 0x389a5cL, 0x389a5cL, -1L, -1L, -1L, 0x389a5cL, 0x389a5cL, 0x389a5cL, 0x389a5cL, 0x389a5cL, 0x389a5cL, -1L, -1L, -1L, -1L, 0x8a5a2bL, 0x8a5a2bL, -1L, -1L, -1L, -1L, -1L, -1L, 0x8a5a2bL, 0x8a5a2bL, -1L, -1L, -1L, -1L };
#define GLIMTAR 16
static const Lastfigur glimtar[GLIMTAR] = {
	{ "dentist", 8, 7, 0, 0, glimtpix_0 },
	{ "game", 8, 7, 0, 0, glimtpix_1 },
	{ "ad", 8, 6, 0, 0, glimtpix_2 },
	{ "law", 8, 7, 0, 0, glimtpix_3 },
	{ "radio", 8, 9, 0, 0, glimtpix_4 },
	{ "aerobic", 8, 7, 0, 0, glimtpix_5 },
	{ "server", 8, 7, 0, 0, glimtpix_6 },
	{ "spa", 8, 6, 0, 0, glimtpix_7 },
	{ "bank", 8, 7, 0, 0, glimtpix_8 },
	{ "lab", 8, 7, 0, 0, glimtpix_9 },
	{ "sky", 8, 7, 0, 0, glimtpix_10 },
	{ "apartments", 8, 7, 0, 0, glimtpix_11 },
	{ "garage", 8, 5, 0, 0, glimtpix_12 },
	{ "dock", 8, 6, 0, 0, glimtpix_13 },
	{ "station", 8, 5, 0, 0, glimtpix_14 },
	{ "roof", 8, 5, 0, 0, glimtpix_15 },
};

#endif
