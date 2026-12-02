/* Genererad av tools/data.mjs ur Thohig/tornet f58dc9c. Ändra inte för hand. */
#include "data.h"

const Tempo tempon[TEMPON] = {
	{ "lang", 0.5, 9, { { 6.0, 7.0, 120.0 }, { 7.0, 9.5, 56.25 }, { 9.5, 11.0, 120.0 }, { 11.0, 13.0, 55.38461538461539 }, { 13.0, 15.5, 150.0 }, { 15.5, 18.5, 67.5 }, { 18.5, 20.0, 120.0 }, { 20.0, 22.0, 102.85714285714286 }, { 22.0, 30.0, 160.0 } } },
	{ "kort", 1.0, 3, { { 6.0, 20.0, 210.0 }, { 20.0, 22.0, 240.0 }, { 22.0, 30.0, 320.0 } } },
};

const char *const tema_namn[18] = { "", "station", "garage", "dock", "lobby", "dentist", "game", "ad", "law", "bank", "sky", "radio", "aerobic", "server", "spa", "lab", "apartments", "roof" };
const Vaningsdata vaningsdata[V_FLOORS] = {
	{ "TB", "Tornplan T-bana", "stationen", 0, TEMA_STATION, 0x3UL, -1.0, -1.0, 0, 0, -1 },
	{ "P2", "Garage", "garaget", 0, TEMA_GARAGE, 0xeUL, -1.0, -1.0, 0, 0, -1 },
	{ "P1", "Garage & lastkaj", "lastkajen", 0, TEMA_DOCK, 0x36UL, -1.0, -1.0, 0, 0, -1 },
	{ "E", "Entr\216", "entr\216n", 0, TEMA_LOBBY, 0x40UL, -1.0, -1.0, 0, 0, -1 },
	{ "1", "Glada Tanden Tandv\214rd", "tandl\212karen", "Tandl\212kartid", TEMA_DENTIST, 0x180UL, 8.0, 17.0, 0, 0, -1 },
	{ "2", "Pixel & Planka Spelstudio", "spelstudion", "L\212mnar ett spelmanus", TEMA_GAME, 0x80UL, 7.0, 19.0, 0, 0, -1 },
	{ "3", "Rymdkakan Reklambyr\214", "reklambyr\214n", "Kundm\232te om en reklamfilm", TEMA_AD, 0x80UL, 7.0, 19.0, 0, 0, -1 },
	{ "4", "Kvarnstr\232m Advokater", "advokatbyr\214n", "Juridisk r\214dgivning", TEMA_LAW, 0x280UL, 7.0, 19.0, 0, 0, -1 },
	{ "5", "Guldbanken", "banken", "Ska ta ett l\214n", TEMA_BANK, 0x480UL, 9.0, 16.0, 0, 0, -1 },
	{ "6", "Sky Lobby & Sky Caf\216", "sky lobbyn", "Fika i Sky Caf\216", TEMA_SKY, 0x1800UL, 7.5, 18.0, 1, 0, -1 },
	{ "7", "Kanal 97 FM", "radiostationen", "Ska intervjuas i radio", TEMA_RADIO, 0x2080UL, -1.0, -1.0, 0, 0, -1 },
	{ "8", "Svettis Aerobic", "aerobicstudion", "Aerobicpass", TEMA_AEROBIC, 0x4080UL, 6.0, 21.0, 0, 0, -1 },
	{ "9", "Modemkungen ISP", "serverhallen", "Klagar p\214 sitt modem", TEMA_SERVER, 0x8080UL, -1.0, -1.0, 0, 0, -1 },
	{ "10", "Vovve Spa", "hundsalongen", "H\212mtar sin nyklippta pudel", TEMA_SPA, 0x10080UL, 8.0, 18.0, 0, 0, -1 },
	{ "11", "Quasar Laboratorium", "labbet", "Levererar provr\232r", TEMA_LAB, 0x80UL, 7.0, 19.0, 0, 0, -1 },
	{ "12", "Bost\212der", "hemma", 0, TEMA_APARTMENTS, 0x60000UL, -1.0, -1.0, 0, 0, 0 },
	{ "13", "Bost\212der", "hemma", 0, TEMA_APARTMENTS, 0x60000UL, -1.0, -1.0, 0, 0, 1 },
	{ "14", "Bost\212der", "hemma", 0, TEMA_APARTMENTS, 0x60000UL, -1.0, -1.0, 0, 0, 2 },
	{ "T", "Takterrassen", "takterrassen", "Utsikt fr\214n takterrassen", TEMA_ROOF, 0x180000UL, 9.0, 20.0, 0, 1, -1 },
};

const char *const grupp_namn[7] = { "", "l\214g", "tbana", "express", "h\232g", "varu", "panorama" };
const Hissdata hissdata[HISSAR] = {
	{ "L1", 0xc0392bUL, GRUPP_LAG, { 0, 1, 2, 3, 4, 5, 6, 7, 8, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 }, { 0, 1, 2, 3, 4, 5, 6, 7, 8, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 }, 9, 9, 0, 0, 8, 8, 3, 3, -1, 0, 0, 0, 0, 800.0, { 3, 8, 7 }, 624.0 },
	{ "L2", 0xd35400UL, GRUPP_LAG, { 0, 1, 2, 3, 4, 5, 6, 7, 8, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 }, { 0, 1, 2, 3, 4, 5, 6, 7, 8, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 }, 9, 9, 0, 0, 8, 8, 2, 3, -1, 0, 0, 0, 0, 800.0, { 6, 3, 3 }, 740.0 },
	{ "X1", 0xd4a017UL, GRUPP_TBANA, { 0, 3, 9, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 }, { 0, 1, 3, 4, 9, 10, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 }, { 1, 4, 10, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 }, 3, 6, 3, 0, 9, 10, 3, 3, -1, 1, 0, 1, 0, 1600.0, { -1, -1, -1 }, 972.0 },
	{ "X2", 0xb8860bUL, GRUPP_EXPRESS, { 3, 9, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 }, { 3, 4, 9, 10, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 }, { 4, 10, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 }, 2, 4, 2, 3, 9, 10, 9, 3, -1, 1, 0, 1, 0, 1600.0, { -1, -1, -1 }, 1088.0 },
	{ "H1", 0x008080UL, GRUPP_HOG, { 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 }, { 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 }, 10, 10, 0, 9, 18, 18, 9, 9, -1, 0, 0, 0, 0, 800.0, { 9, 9, 14 }, 624.0 },
	{ "H2", 0x2a5db0UL, GRUPP_HOG, { 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 }, { 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 }, 10, 10, 0, 9, 18, 18, 13, 9, -1, 0, 0, 0, 0, 800.0, { 13, 9, 16 }, 740.0 },
	{ "V", 0x808080UL, GRUPP_VARU, { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, -1 }, { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, -1 }, { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 }, 19, 19, 0, 0, 18, 18, 2, 2, -1, 0, 1, 0, 0, 1600.0, { -1, -1, -1 }, 856.0 },
	{ "P", 0x93379eUL, GRUPP_PANORAMA, { 0, 3, 9, 18, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 }, { 0, 3, 9, 18, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 }, 4, 4, 0, 0, 18, 18, 3, 3, 11, 0, 0, 0, 1, 800.0, { -1, -1, -1 }, 1220.0 },
};

const char *const plats_namn[5] = { "", "stand", "chair", "door", "desk" };
const char *const syns_namn[7] = { "", "hall", "break", "control", "reception", "terrace", "gondola" };
const char *const post_namn[7] = { "", "chief", "producer", "boiler", "reception", "terrace", "gondola" };
const char *const mal_namn[9] = { "", "platform", "kiosk", "dock", "vending", "roof", "break", "cafe", "job" };
const char *const roll_namn[23] = { "", "vaktm\212stare", "nattdj", "nattekniker", "driftchef", "bildproducent", "receptionist", "f\232nsterputsare", "lastare", "vikarie", "kv\212llsv\212rd", "v\212ktare", "st\212dare", "bud", "hisstekniker", "flyttgubbe", "ambulans", "arbetsledare", "r\214nare", "brandman", "r\212ddare", "hund", "hundfris\232r" };
const char *const sak_namn[4] = { "", "crt", "mixer", "paper" };
static const Plats platser_0[6] = {
	{ 412.0, PLATS_STAND, 1, 0.0, SYNS_HALL, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 0, 0, 0, 0, 0, 0, -1, "K\232per en kv\212llstidning i kiosken" },
	{ 464.0, PLATS_STAND, 1, 0.0, SYNS_HALL, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 0, 0, 0, 0, 0, 0, -1, "L\212ser tidtabellen" },
	{ 371.0, PLATS_CHAIR, 1, 0.0, SYNS_HALL, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 0, 0, 0, 0, 0, 0, -1, "Sitter p\214 en b\212nk p\214 perrongen" },
	{ 389.0, PLATS_CHAIR, -1, 0.0, SYNS_HALL, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 0, 0, 0, 0, 0, 0, -1, "Sitter p\214 en b\212nk p\214 perrongen" },
	{ 490.0, PLATS_STAND, 1, 0.0, SYNS_HALL, POST_INGEN, MAL_PLATFORM, ROLL_INGEN, SAK_INGEN, 0, 0, 0, 0, 0, 0, -1, "St\214r p\214 perrongen och tittar p\214 t\214gen" },
	{ 434.0, PLATS_STAND, -1, 0.0, SYNS_HALL, POST_INGEN, MAL_KIOSK, ROLL_INGEN, SAK_INGEN, 0, 0, 0, 0, 0, 0, -1, "K\232per en korv med br\232d i kiosken" },
};
static const Plats platser_1[6] = {
	{ 414.0, PLATS_CHAIR, 1, 0.0, SYNS_BREAK, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 0, 0, 0, 1, 0, 0, -1, "Fikar i soffan i personalrummet" },
	{ 438.0, PLATS_CHAIR, 1, 0.0, SYNS_BREAK, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 0, 0, 0, 1, 0, 0, -1, "L\212ser kv\212llstidningen i soffan i personalrummet" },
	{ 462.0, PLATS_CHAIR, -1, 0.0, SYNS_BREAK, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 0, 0, 0, 1, 0, 0, -1, "Pratar av sig i soffan i personalrummet" },
	{ 498.0, PLATS_CHAIR, 1, 0.0, SYNS_BREAK, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 0, 0, 0, 1, 0, 0, -1, "L\232ser korsordet vid bordet i personalrummet" },
	{ 542.0, PLATS_CHAIR, -1, 0.0, SYNS_BREAK, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 0, 0, 0, 1, 0, 0, -1, "\200ter matl\214dan vid bordet i personalrummet" },
	{ 570.0, PLATS_STAND, 1, 0.0, SYNS_BREAK, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 0, 0, 0, 1, 0, 0, -1, "Letar i kylsk\214pet \320 vem har tagit min yoghurt?" },
};
static const Plats platser_2[5] = {
	{ 262.0, PLATS_DOOR, 0, 0.0, SYNS_INGEN, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 1, 0, 0, 0, 0, 0, -1, "Letar i f\232rr\214det vid lastkajen" },
	{ 452.0, PLATS_DESK, 1, 0.0, SYNS_CONTROL, POST_CHIEF, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 0, 0, 0, 0, 0, 0, -1, "Sitter vid kontrollbordet och h\214ller \232gonen p\214 sk\212rmarna" },
	{ 540.0, PLATS_DESK, -1, 0.0, SYNS_CONTROL, POST_PRODUCER, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 0, 0, 0, 0, 0, 0, -1, "Klipper bilden vid bevakningssk\212rmen" },
	{ 366.0, PLATS_STAND, 1, 0.0, SYNS_HALL, POST_BOILER, MAL_INGEN, ROLL_VAKTMASTARE, SAK_INGEN, 0, 0, 0, 0, 0, 0, -1, "Pysslar med pannan i pannrummet" },
	{ 200.0, PLATS_STAND, 0, 0.0, SYNS_INGEN, POST_INGEN, MAL_DOCK, ROLL_INGEN, SAK_INGEN, 0, 0, 0, 0, 0, 0, -1, "Sitter p\214 flyttbilens bakgavel och delar en macka med flyttgubbarna" },
};
static const Plats platser_3[2] = {
	{ 386.0, PLATS_DESK, 1, 0.0, SYNS_RECEPTION, POST_RECEPTION, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 0, 0, 0, 0, 0, 0, -1, "Sitter i receptionen: \042V\212lkommen till Tornet!\042" },
	{ 450.0, PLATS_STAND, -1, 0.0, SYNS_HALL, POST_INGEN, MAL_VENDING, ROLL_INGEN, SAK_INGEN, 0, 0, 0, 0, 0, 0, -1, "V\212ljer godis ur automaten i entr\216n" },
};
static const Plats platser_4[5] = {
	{ 132.0, PLATS_DOOR, 0, 0.0, SYNS_INGEN, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 1, 0, 0, 0, 0, 0, -1, "Inne i personalrummet" },
	{ 240.0, PLATS_CHAIR, -1, 14.0, SYNS_INGEN, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 0, 0, 0, 0, 0, 0, -1, "Ligger i tandl\212karstolen \320 gapa stort!" },
	{ 354.0, PLATS_CHAIR, 1, 6.0, SYNS_INGEN, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 0, 0, 0, 0, 0, 0, -1, "Sitter i v\212ntrummet med en tidning fr\214n -96" },
	{ 396.0, PLATS_CHAIR, 1, 6.0, SYNS_INGEN, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 0, 0, 0, 0, 0, 0, -1, "Sitter i v\212ntrummet och tittar p\214 fiskarna" },
	{ 438.0, PLATS_CHAIR, 1, 6.0, SYNS_INGEN, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 0, 0, 0, 0, 0, 0, -1, "Sitter i v\212ntrummet och nynnar" },
};
static const Plats platser_5[5] = {
	{ 122.0, PLATS_CHAIR, 1, -4.0, SYNS_INGEN, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 0, 0, 0, 0, 0, 0, -1, "Spelar Game Boy i sitts\212cken" },
	{ 196.0, PLATS_DESK, 1, 8.0, SYNS_INGEN, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_CRT, 1, 0, 0, 0, 0, 0, -1, "Kodar vid sin CRT-sk\212rm" },
	{ 290.0, PLATS_DESK, 1, 8.0, SYNS_INGEN, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_CRT, 1, 0, 0, 0, 0, 0, -1, "Ritar pixelgrafik" },
	{ 384.0, PLATS_DESK, 1, 8.0, SYNS_INGEN, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_CRT, 1, 0, 0, 0, 0, 0, -1, "Fels\232ker en bugg" },
	{ 470.0, PLATS_STAND, 1, 0.0, SYNS_INGEN, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 0, 0, 0, 0, 0, 0, -1, "Testar arkadspelet" },
};
static const Plats platser_6[5] = {
	{ 212.0, PLATS_STAND, 0, 0.0, SYNS_INGEN, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 1, 1, 0, 0, 0, 0, -1, "Brainstormar vid moodboarden" },
	{ 262.0, PLATS_STAND, 0, 0.0, SYNS_INGEN, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 1, 1, 0, 0, 0, 0, -1, "Brainstormar vid moodboarden" },
	{ 326.0, PLATS_STAND, 1, 0.0, SYNS_INGEN, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 0, 0, 0, 0, 0, 0, -1, "Spelar pingis" },
	{ 410.0, PLATS_STAND, -1, 0.0, SYNS_INGEN, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 0, 0, 0, 0, 0, 0, -1, "Spelar pingis" },
	{ 482.0, PLATS_DOOR, 0, 0.0, SYNS_INGEN, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 1, 0, 0, 0, 0, 0, -1, "Sitter i m\232tesrummet" },
};
static const Plats platser_7[4] = {
	{ 196.0, PLATS_STAND, -1, 0.0, SYNS_INGEN, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 0, 0, 0, 0, 0, 0, -1, "Letar i lagb\232ckerna" },
	{ 266.0, PLATS_CHAIR, 1, 8.0, SYNS_INGEN, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 0, 0, 0, 0, 0, 0, -1, "L\212ser i Chesterfieldf\214t\232ljen" },
	{ 340.0, PLATS_DOOR, 0, 0.0, SYNS_INGEN, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 1, 0, 0, 0, 0, 0, -1, "Inne p\214 kontor 401" },
	{ 456.0, PLATS_DOOR, 0, 0.0, SYNS_INGEN, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 1, 0, 0, 0, 0, 0, -1, "Inne p\214 kontor 402" },
};
static const Plats platser_8[4] = {
	{ 140.0, PLATS_DOOR, 0, 0.0, SYNS_INGEN, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 1, 0, 0, 0, 0, 0, -1, "R\212knar guldtackor i valvet" },
	{ 280.0, PLATS_DESK, 0, 8.0, SYNS_INGEN, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 1, 1, 0, 0, 0, 0, -1, "R\212knar sedlar i kassa 1" },
	{ 372.0, PLATS_DESK, 0, 8.0, SYNS_INGEN, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 1, 1, 0, 0, 0, 0, -1, "St\212mplar blanketter i tre exemplar" },
	{ 482.0, PLATS_STAND, -1, 0.0, SYNS_INGEN, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 0, 0, 0, 0, 0, 0, -1, "St\214r i k\232 till kassan" },
};
static const Plats platser_9[4] = {
	{ 250.0, PLATS_CHAIR, 1, 12.0, SYNS_INGEN, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 0, 0, 0, 0, 0, 0, -1, "Fikar i Sky Caf\216 med utsikt" },
	{ 294.0, PLATS_CHAIR, -1, 12.0, SYNS_INGEN, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 0, 0, 0, 0, 0, 0, -1, "Fikar i Sky Caf\216 med utsikt" },
	{ 360.0, PLATS_CHAIR, 1, 12.0, SYNS_INGEN, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 0, 0, 0, 0, 0, 0, -1, "Fikar i Sky Caf\216 med utsikt" },
	{ 404.0, PLATS_CHAIR, -1, 12.0, SYNS_INGEN, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 0, 0, 0, 0, 0, 0, -1, "Fikar i Sky Caf\216 med utsikt" },
};
static const Plats platser_10[4] = {
	{ 140.0, PLATS_DOOR, 0, 0.0, SYNS_INGEN, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 1, 0, 0, 0, 0, 0, -1, "Spelar in en reklamjingel i studio B" },
	{ 236.0, PLATS_DESK, 1, 8.0, SYNS_INGEN, POST_INGEN, MAL_INGEN, ROLL_NATTDJ, SAK_MIXER, 1, 0, 0, 0, 0, 0, -1, "K\232r direkts\212ndning \320 \042n\212sta l\214t \212r en riktig d\212nga!\042" },
	{ 330.0, PLATS_DESK, 1, 8.0, SYNS_INGEN, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_MIXER, 1, 0, 0, 0, 0, 0, -1, "Mixar jinglar" },
	{ 452.0, PLATS_CHAIR, -1, 6.0, SYNS_INGEN, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 0, 0, 0, 0, 0, 0, -1, "V\212ntar p\214 att bli intervjuad i radio" },
};
static const Plats platser_11[7] = {
	{ 150.0, PLATS_STAND, 0, 0.0, SYNS_INGEN, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 1, 1, 1, 0, 0, 0, -1, "Leder passet: \042Och KN\200LYFT!\042" },
	{ 214.0, PLATS_STAND, 0, 0.0, SYNS_INGEN, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 0, 1, 1, 0, 0, 0, -1, "K\232r aerobics i benv\212rmare" },
	{ 268.0, PLATS_STAND, 0, 0.0, SYNS_INGEN, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 0, 1, 1, 0, 0, 0, -1, "K\232r aerobics i benv\212rmare" },
	{ 322.0, PLATS_STAND, 0, 0.0, SYNS_INGEN, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 0, 1, 1, 0, 0, 0, -1, "K\232r aerobics i benv\212rmare" },
	{ 376.0, PLATS_STAND, 0, 0.0, SYNS_INGEN, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 0, 1, 1, 0, 0, 0, -1, "K\232r aerobics i benv\212rmare" },
	{ 430.0, PLATS_STAND, 0, 0.0, SYNS_INGEN, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 0, 1, 1, 0, 0, 0, -1, "K\232r aerobics i benv\212rmare" },
	{ 607.0, PLATS_STAND, 1, 0.0, SYNS_TERRACE, POST_TERRACE, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 0, 0, 0, 0, 0, 0, -1, "Tar emot m\232blerna fr\214n hissbalken p\214 takterrassen" },
};
static const Plats platser_12[4] = {
	{ 146.0, PLATS_DESK, 1, 8.0, SYNS_INGEN, POST_INGEN, MAL_INGEN, ROLL_NATTEKNIKER, SAK_CRT, 1, 0, 0, 0, 0, 0, -1, "\205vervakar 56k-modemen" },
	{ 262.0, PLATS_STAND, 0, 0.0, SYNS_INGEN, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 1, 1, 0, 0, 0, 0, -1, "Byter en n\212tverkskabel" },
	{ 372.0, PLATS_STAND, 0, 0.0, SYNS_INGEN, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 0, 1, 0, 0, 0, 0, -1, "Startar om servern \320 \042har du testat att starta om?\042" },
	{ 486.0, PLATS_DOOR, 0, 0.0, SYNS_INGEN, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 1, 0, 0, 0, 0, 0, -1, "Inne i det iskalla kylrummet" },
};
static const Plats platser_13[3] = {
	{ 140.0, PLATS_DOOR, 0, 0.0, SYNS_INGEN, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 1, 0, 0, 0, 0, 0, -1, "Matar hundarna i kenneln" },
	{ 344.0, PLATS_STAND, -1, 0.0, SYNS_INGEN, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 1, 0, 0, 0, 0, 0, -1, "Klipper en pudel" },
	{ 452.0, PLATS_CHAIR, 1, 6.0, SYNS_INGEN, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 0, 0, 0, 0, 0, 0, -1, "L\212mnar in sin tax f\232r klippning" },
};
static const Plats platser_14[4] = {
	{ 140.0, PLATS_DOOR, 0, 0.0, SYNS_INGEN, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 1, 0, 0, 0, 0, 0, -1, "Inne i renrummet i skyddsdr\212kt" },
	{ 236.0, PLATS_STAND, 0, 0.0, SYNS_INGEN, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 1, 1, 0, 0, 0, 0, -1, "Blandar en misst\212nkt gr\232n v\212tska" },
	{ 330.0, PLATS_STAND, 1, 0.0, SYNS_INGEN, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 0, 0, 0, 0, 0, 0, -1, "Tittar p\214 teslaspolen (p\214 s\212kert avst\214nd)" },
	{ 430.0, PLATS_DESK, 1, 8.0, SYNS_INGEN, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_PAPER, 1, 0, 0, 0, 0, 0, -1, "Skriver en rapport om den gr\232na v\212tskan" },
};
static const Plats platser_15[6] = {
	{ 122.0, PLATS_CHAIR, -1, 6.0, SYNS_INGEN, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 0, 0, 0, 0, 0, 0, 0, "Sitter i soffan och tittar p\214 TV" },
	{ 186.0, PLATS_STAND, 1, 0.0, SYNS_INGEN, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 0, 0, 0, 0, 0, 0, 0, "Lagar mat i k\232ket" },
	{ 266.0, PLATS_CHAIR, -1, 4.0, SYNS_INGEN, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 0, 0, 0, 0, 1, 0, 0, "Sover i s\212ngen" },
	{ 358.0, PLATS_CHAIR, -1, 6.0, SYNS_INGEN, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 0, 0, 0, 0, 0, 0, 1, "Sitter i soffan och l\212ser" },
	{ 404.0, PLATS_DESK, 1, 8.0, SYNS_INGEN, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_CRT, 0, 0, 0, 0, 0, 0, 1, "Surfar p\214 n\212tet med 56k-modem" },
	{ 486.0, PLATS_CHAIR, -1, 4.0, SYNS_INGEN, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 0, 0, 0, 0, 1, 0, 1, "Sover i s\212ngen" },
};
static const Plats platser_16[6] = {
	{ 122.0, PLATS_CHAIR, -1, 6.0, SYNS_INGEN, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 0, 0, 0, 0, 0, 0, 0, "Sitter i soffan och tittar p\214 TV" },
	{ 186.0, PLATS_STAND, 1, 0.0, SYNS_INGEN, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 0, 0, 0, 0, 0, 0, 0, "Lagar mat i k\232ket" },
	{ 266.0, PLATS_CHAIR, -1, 4.0, SYNS_INGEN, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 0, 0, 0, 0, 1, 0, 0, "Sover i s\212ngen" },
	{ 358.0, PLATS_CHAIR, -1, 6.0, SYNS_INGEN, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 0, 0, 0, 0, 0, 0, 1, "Sitter i soffan och l\212ser" },
	{ 404.0, PLATS_DESK, 1, 8.0, SYNS_INGEN, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_CRT, 0, 0, 0, 0, 0, 0, 1, "Surfar p\214 n\212tet med 56k-modem" },
	{ 486.0, PLATS_CHAIR, -1, 4.0, SYNS_INGEN, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 0, 0, 0, 0, 1, 0, 1, "Sover i s\212ngen" },
};
static const Plats platser_17[6] = {
	{ 122.0, PLATS_CHAIR, -1, 6.0, SYNS_INGEN, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 0, 0, 0, 0, 0, 0, 0, "Sitter i soffan och tittar p\214 TV" },
	{ 186.0, PLATS_STAND, 1, 0.0, SYNS_INGEN, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 0, 0, 0, 0, 0, 0, 0, "Lagar mat i k\232ket" },
	{ 266.0, PLATS_CHAIR, -1, 4.0, SYNS_INGEN, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 0, 0, 0, 0, 1, 0, 0, "Sover i s\212ngen" },
	{ 358.0, PLATS_CHAIR, -1, 6.0, SYNS_INGEN, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 0, 0, 0, 0, 0, 0, 1, "Sitter i soffan och l\212ser" },
	{ 404.0, PLATS_DESK, 1, 8.0, SYNS_INGEN, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_CRT, 0, 0, 0, 0, 0, 0, 1, "Surfar p\214 n\212tet med 56k-modem" },
	{ 486.0, PLATS_CHAIR, -1, 4.0, SYNS_INGEN, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 0, 0, 0, 0, 1, 0, 1, "Sover i s\212ngen" },
};
static const Plats platser_18[7] = {
	{ 150.0, PLATS_CHAIR, 1, 8.0, SYNS_INGEN, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 0, 0, 0, 0, 0, 0, -1, "Sitter p\214 en b\212nk i taktr\212dg\214rden" },
	{ 210.0, PLATS_CHAIR, 1, 8.0, SYNS_INGEN, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 0, 0, 0, 0, 0, 0, -1, "Sitter p\214 en b\212nk i taktr\212dg\214rden" },
	{ 270.0, PLATS_CHAIR, 1, 8.0, SYNS_INGEN, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 0, 0, 0, 0, 0, 0, -1, "Sitter p\214 en b\212nk i taktr\212dg\214rden" },
	{ 330.0, PLATS_STAND, -1, 0.0, SYNS_INGEN, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 0, 0, 0, 0, 0, 0, -1, "Vattnar tomaterna i taktr\212dg\214rden" },
	{ 380.0, PLATS_STAND, 0, 0.0, SYNS_INGEN, POST_INGEN, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 0, 1, 0, 0, 0, 0, -1, "Tar en selfie med utsikten" },
	{ 607.0, PLATS_STAND, 1, 0.0, SYNS_GONDOLA, POST_GONDOLA, MAL_INGEN, ROLL_INGEN, SAK_INGEN, 0, 0, 0, 0, 0, 0, -1, "Putsar tornets f\232nster fr\214n gondolen" },
	{ 300.0, PLATS_CHAIR, 1, 0.0, SYNS_INGEN, POST_INGEN, MAL_ROOF, ROLL_INGEN, SAK_INGEN, 0, 0, 0, 0, 0, 0, -1, "Dricker termoskaffe p\214 en b\212nk i taktr\212dg\214rden" },
};
const Platslista platser[V_FLOORS] = {
	{ 6, platser_0 },
	{ 6, platser_1 },
	{ 5, platser_2 },
	{ 2, platser_3 },
	{ 5, platser_4 },
	{ 5, platser_5 },
	{ 5, platser_6 },
	{ 4, platser_7 },
	{ 4, platser_8 },
	{ 4, platser_9 },
	{ 4, platser_10 },
	{ 7, platser_11 },
	{ 4, platser_12 },
	{ 3, platser_13 },
	{ 4, platser_14 },
	{ 6, platser_15 },
	{ 6, platser_16 },
	{ 6, platser_17 },
	{ 7, platser_18 }
};

const char *const namnlista[NAMN_ANTAL] = {
	"Lisa", "Omar", "Kim", "Sara", "Johan", "Fatima", "Erik", "Maja", "Ali", "Elsa",
	"Nils", "Amira", "Oskar", "Linnea", "Ahmed", "Ida", "Viktor", "Leila", "Hugo", "Tove",
	"Mehmet", "Agnes", "Gustav", "Noor", "Emil", "Saga", "Pelle", "Yasmin", "Kalle", "Frida",
	"Anton", "Zainab", "Lars", "Moa", "Jonas", "Hanna", "Dani", "Sven", "Ebba", "Ivan",
	"M\212rta", "Robin", "Klara", "Bosse", "Wilma", "Sami", "Greta", "Ludvig", "Selma", "Arvid",
	"Nadia", "Olle", "Vera", "Theo", "Alva", "Kent", "Jenny", "Tobbe", "Sanna", "Micke",
	"Astrid", "Bilal", "Cecilia", "David", "Elin", "Farah", "G\232sta", "Hassan", "Ingrid", "Jakob",
	"Karin", "Leo", "Mira", "Nora", "Otto", "Pia", "Rasmus", "Sofia", "Tariq", "Ulla",
	"Vilhelm", "Yusuf", "\201sa", "\205rjan", "Liam", "Hedda", "Isak", "Juni", "Malte", "Stina",
	"Felix", "Lova", "Samir", "Tilda", "Vincent", "Ellen", "Kasper", "Rut", "Aron", "Dalia",
};

const Personal personal[PERSONAL] = {
	{ "gunbritt", "Gun-Britt", "Driftchef \341 dagskiftet 06\32022", ROLL_DRIFTCHEF, POST_CHIEF, 6.0, 22.0, -1.0, 68.0, 0.85, 1.1, 7, 1, 1, 0, POST_PRODUCER, -1, 3, { { 9.7, 25.0, MAL_BREAK, "F\232rmiddagsfika i personalrummet" }, { 12.3, 45.0, MAL_BREAK, "Lunch \320 matl\214dan i personalrummets mikro" }, { 14.7, 25.0, MAL_BREAK, "Eftermiddagsfika \320 lugnt p\214 sk\212rmarna" } }, { 0xf6c48fUL, 0x2a5db0UL, 0x2b2f45UL, 0xb0b0b8UL, 0xffe14dUL, 5, 4, 0, 0 } },
	{ "rune", "Rune", "Driftchef \341 nattskiftet 22\32006", ROLL_DRIFTCHEF, POST_CHIEF, 22.0, -1.0, 21.6, 92.0, 0.2, 0.9, 9, 0, 1, 0, POST_PRODUCER, -1, 2, { { 25.4, 40.0, MAL_BREAK, "Nattfika \320 mackor och termoskaffe i personalrummet" }, { 28.3, 30.0, MAL_BREAK, "Sista koppen innan morgonen" } }, { 0xe0ac7aUL, 0x6b4a2bUL, 0x3a3a3aUL, 0x3a2a1aUL, 0xffe14dUL, 1, 4, 0, 1 } },
	{ "ludde", "Ludde", "Bildproducent \341 dagskiftet 06\32022", ROLL_BILDPRODUCENT, POST_PRODUCER, 6.0, 22.0, -1.0, 74.0, 0.6, 1.15, 8, 0, 1, 0, POST_CHIEF, -1, 2, { { 11.0, 20.0, MAL_VENDING, "Godis ur automaten i entr\216n \320 kameran f\214r sk\232ta sig sj\212lv" }, { 13.8, 30.0, MAL_BREAK, "Kaffe i personalrummet" } }, { 0xffdbb8UL, 0x38d9a9UL, 0x1f6f8bUL, 0xd9a441UL, 0xffe14dUL, 3, 3, 0, 1 } },
	{ "siv", "Siv", "Nattbevakare \341 nattskiftet 22\32006", ROLL_BILDPRODUCENT, POST_PRODUCER, 22.0, -1.0, 21.65, 61.0, 0.75, 1.0, 6, 1, 1, 0, POST_CHIEF, -1, 2, { { 23.9, 35.0, MAL_PLATFORM, "Ut p\214 perrongen \320 ser sista t\214get g\214" }, { 27.0, 35.0, MAL_BREAK, "Nattmacka i personalrummet" } }, { 0xa8693fUL, 0x5a2a6eUL, 0x2b2d6eUL, 0x1b1033UL, 0xffe14dUL, 4, 0, 0, 0 } },
	{ "berit", "Berit", "Receptionist \341 07\32019", ROLL_RECEPTIONIST, POST_RECEPTION, 7.0, 19.0, 6.8, 64.0, 0.4, 1.0, 7, 1, 0, 1, POST_INGEN, -1, 3, { { 10.0, 30.0, MAL_CAFE, "F\232rmiddagsfika i Sky Caf\216" }, { 12.25, 45.0, MAL_BREAK, "Lunch i personalrummet" }, { 15.0, 25.0, MAL_CAFE, "En latte i Sky Caf\216" } }, { 0xffe4c8UL, 0xc0392bUL, 0x2b2f45UL, 0xd9a441UL, 0xffe14dUL, 5, 2, 0, 0 } },
	{ "hasse", "Hasse", "F\232nsterputsare \341 Klart Glas", ROLL_FONSTERPUTSARE, POST_GONDOLA, 7.6, 17.6, 7.4, 84.0, 0.7, 1.0, 9, 0, 0, 0, POST_INGEN, -1, 3, { { 10.4, 25.0, MAL_ROOF, "Termoskaffe i taktr\212dg\214rden" }, { 12.6, 40.0, MAL_KIOSK, "Lunch \320 korv med br\232d i kiosken p\214 stationen" }, { 14.9, 20.0, MAL_ROOF, "En cigg och utsikten p\214 taket" } }, { 0xf6c48fUL, 0x2a5db0UL, 0x2a5db0UL, 0x5a3a1aUL, 0xffe14dUL, 4, 0, 0, 1 } },
	{ "bosse", "Bosse", "Vaktm\212stare \341 07\32016", ROLL_VAKTMASTARE, POST_BOILER, 7.0, 16.0, 6.9, 88.0, 0.55, 0.95, 8, 1, 0, 0, POST_INGEN, -1, 6, { { 8.4, 30.0, MAL_JOB, "Byter ett lysr\232r" }, { 9.9, 20.0, MAL_BREAK, "Kaffe och wienerbr\232d i personalrummet" }, { 11.1, 30.0, MAL_JOB, "Lagar en knarrande d\232rr" }, { 12.2, 40.0, MAL_KIOSK, "Lunch \320 korv med mos i kiosken p\214 stationen" }, { 13.6, 30.0, MAL_JOB, "Kollar ventilationen" }, { 14.8, 25.0, MAL_JOB, "Sm\232rjer d\232rrg\214ngj\212rnen" } }, { 0xe0ac7aUL, 0x6b8e3aUL, 0x3a4a2aUL, 0x8a8a8aUL, 0xffe14dUL, 1, 4, 0, 0 } },
	{ "mona", "Mona", "Lastare p\214 Lyft & B\212r \341 hissbalken", ROLL_LASTARE, POST_TERRACE, 0.0, -1.0, -2.0, 70.0, 0.6, 1.0, 8, 0, 0, 0, POST_INGEN, -1, 0, { { 0 } }, { 0xd9a066UL, 0xff8c42UL, 0x3a3a3aUL, 0x2a1d14UL, 0xffe14dUL, 1, 0, 0, 0 } },
	{ "kicki", "Kicki", "Vikarie fr\214n Kontorsservice \341 receptionen", ROLL_VIKARIE, POST_RECEPTION, 0.0, -1.0, -2.0, 58.0, 0.7, 1.1, 6, 1, 0, 0, POST_INGEN, 4, 0, { { 0 } }, { 0xf6c48fUL, 0xff6fb5UL, 0x2b2d6eUL, 0x2a1a10UL, 0xffe14dUL, 2, 0, 0, 0 } },
	{ "yvonne", "Yvonne", "Kv\212llsv\212rd \341 19\32007", ROLL_KVALLSVARD, POST_RECEPTION, 19.0, -1.0, 19.0, 66.0, 0.65, 1.0, 7, 1, 0, 1, POST_INGEN, -1, 3, { { 21.6, 20.0, MAL_VENDING, "Kv\212llsgodis ur automaten i entr\216n" }, { 25.0, 35.0, MAL_BREAK, "Nattfika i personalrummet \320 te och kn\212ckebr\232d" }, { 28.0, 20.0, MAL_PLATFORM, "Ut p\214 perrongen \320 lyssnar efter f\232rsta t\214get" } }, { 0xc68a5aUL, 0x2a3f8fUL, 0x2b2d6eUL, 0x1b1033UL, 0xffe14dUL, 2, 0, 0, 0 } },
};

const char *const sort_namn[5] = { "", "emp", "vis", "staff", "res" };
const char *const egen_namn[8] = { "", "gn\212ll", "d\232rr", "kaffe", "trappa", "pratig", "bus", "pizza" };
const Stamgast stamgaster[STAMGASTER] = {
	{ "gunnar", "Gunnar", "Del\212gare p\214 Kvarnstr\232m Advokater \320 hatar att v\212nta", EGEN_GNALL, SORT_EMP, 7, 7.95, 17.55, 12.0, 1.0, "", { 0xffdbb8UL, 0xffffffUL, 0x3a3a3aUL, 0xe8e8e8UL, 0xff5d73UL, 2, 1, 1, 0 } },
	{ "doris", "Doris", "AD p\214 Rymdkakan Reklambyr\214 \320 h\214ller alltid upp d\232rren", EGEN_DORR, SORT_EMP, 6, 8.15, 17.2, 11.6, 1.0, "", { 0xa8693fUL, 0xff6fb5UL, 0x5a2a6eUL, 0xff4fa3UL, 0xffd23fUL, 4, 0, 0, 1 } },
	{ "kurt", "Kurt", "N\212tverkstekniker p\214 Modemkungen \320 lever p\214 kaffe", EGEN_KAFFE, SORT_EMP, 12, 7.6, 18.1, 99.0, 1.0, "", { 0xf6c48fUL, 0x4dd2ffUL, 0x1f6f8bUL, 0x5a3412UL, 0x4dd2ffUL, 0, 0, 0, 0 } },
	{ "fia", "Fia", "Instrukt\232r p\214 Svettis Aerobic \320 tar ALLTID trappan", EGEN_TRAPPA, SORT_EMP, 11, 7.25, 20.8, 12.4, 1.0, "", { 0xd9a066UL, 0x7cf06bUL, 0xff5d73UL, 0xd9a441UL, 0x7cf06bUL, 3, 0, 0, 1 } },
	{ "majken", "Majken", "87 \214r, bor p\214 13 \320 pratar med alla i hissen", EGEN_PRATIG, SORT_RES, -1, -1.0, -1.0, -1.0, 0.6, "pensioner", { 0xffe4c8UL, 0xb388ffUL, 0x6b4f2aUL, 0xe8e8e8UL, 0xb388ffUL, 5, 0, 0, 0 } },
	{ "olle", "Lill-Olle", "8 \214r, bor p\214 12 \320 \212lskar hissknappar", EGEN_BUS, SORT_RES, -1, -1.0, -1.0, -1.0, 1.0, "child", { 0xffdbb8UL, 0xffd23fUL, 0x2b2d6eUL, 0xb8461fUL, 0xffd23fUL, 1, 5, 0, 1 } },
	{ "pelle", "Pizza-Pelle", "Pizzabud \320 levererar till natts\212ndningen varje natt", EGEN_PIZZA, SORT_VIS, -1, -1.0, -1.0, -1.0, 1.0, "", { 0x7a4a2aUL, 0xff8c42UL, 0x3a3a3aUL, 0x2a1a10UL, 0xff8c42UL, 0, 0, 0, 1 } },
};

const char *const replik_namn[17] = { "", "trapped", "after_fire", "after_power", "rope", "after_pano", "wait", "board", "hold", "coffee", "stairs", "after_storm", "chat", "after_cable", "buttons", "ride", "arrive" };
static const char *const rep_0[3] = { "Jag har ett m\232te om fem minuter!", "Det h\212r kommer hissbolaget att f\214 betala f\232r!", "Vet ni vad min tid kostar?!" };
static const char *const rep_1[1] = { "Brandlarm mitt i en f\232rhandling. Typiskt." };
static const char *const rep_2[1] = { "Tjugo minuter i m\232rkret! Jag st\212mmer elbolaget." };
static const char *const rep_3[2] = { "Det h\212r kommer hissbolaget att f\214 betala f\232r!", "Min kostym! Selen skrynklar min kostym!" };
static const char *const rep_4[1] = { "Firad ner i rep. Som en s\212ck potatis. Jag st\212mmer." };
static const char *const rep_5[4] = { "Femton sekunder! Jag debiterar 3 000 kr i timmen!", "Det h\212r ska jag skriva ett brev om.", "I mitt f\232rra hus gick hissarna p\214 r\212ls av guld!", "Har n\214gon ringt hissbolaget?!" };
static const char *const rep_6[3] = { "\200ntligen.", "Det var p\214 tiden.", "Mitt kaffe hann kallna." };
static const char *const rep_7[2] = { "Andas lugnt, allihop. Vi tar det tillsammans.", "Ingen fara \320 jag h\214ller er s\212llskap!" };
static const char *const rep_8[1] = { "Alla kom ut, det \212r huvudsaken!" };
static const char *const rep_9[3] = { "V\212nta, det kommer en till!", "Spring, jag h\214ller d\232rren!", "Ingen fara, vi v\212ntar!" };
static const char *const rep_10[2] = { "Utan kaffe \232verlever jag inte det h\212r.", "Servrarna har UPS. Varf\232r har inte hissen det?" };
static const char *const rep_11[1] = { "Servrarna klarade sig p\214 UPS:en. Det gjorde inte jag." };
static const char *const rep_12[3] = { "Kopp nummer {n}. Bara en till.", "Kaffe nummer {n} \320 servrarna klarar sig en stund.", "Kopp {n}! Koffein \212r ocks\214 bandbredd." };
static const char *const rep_13[3] = { "Trappan \212r gratis gym!", "Hissar \212r f\232r fusk! Hopp hopp!", "Kn\212lyft hela v\212gen upp!" };
static const char *const rep_14[2] = { "Jag har varit med om v\212rre \320 1974 satt vi fast i tre timmar.", "N\214gon som vill ha en karamell medan vi v\212ntar?" };
static const char *const rep_15[1] = { "S\214g du brandbilarna? P\214 min tid hade de h\212st!" };
static const char *const rep_16[1] = { "Det bl\214ste s\214 h\212r 1969 ocks\214. D\214 fl\232g taket." };
static const char *const rep_17[1] = { "Jag t\212nde ett ljus och v\212ntade. Man har ju varit med f\232rut." };
static const char *const rep_18[2] = { "Det h\212r gjorde vi p\214 scouterna 1952!", "Akta min handv\212ska, unge man!" };
static const char *const rep_19[1] = { "Firad ner l\212ngs fasaden \320 vid 87! V\212nta tills syjuntan f\214r h\232ra." };
static const char *const rep_20[5] = { "Vad du har vuxit, {who}!", "Visste du att jag var med n\212r huset byggdes?", "Det blir regn i morgon, det k\212nner jag i kn\212t.", "Har du \212tit ordentligt, {who}?", "P\214 min tid fanns det hissf\232rare med m\232ssa!" };
static const char *const rep_21[2] = { "\200r det h\212r ett \212ventyr?!", "Hisskaptenen s\212ger: ingen panik!" };
static const char *const rep_22[1] = { "Jag s\214g en RIKTIG brandbil!!" };
static const char *const rep_23[1] = { "Hissen F\205LL! Coolaste dagen ever!" };
static const char *const rep_24[2] = { "Wiii! Jag FLYGER!", "IGEN! IGEN!" };
static const char *const rep_25[1] = { "Jag h\212ngde i rep utanp\214 huset!! B\212sta dagen!" };
static const char *const rep_26[3] = { "Hihi! ALLA knappar!", "Pip pip pip!", "Jag \212r hisskapten!" };
static const char *const rep_27[3] = { "Snabbare!", "Vi \212r en raket!", "Wiii!" };
static const char *const rep_28[2] = { "Pizza! Varm och god!", "Kanal 97 \320 din kalzone \212r h\212r!" };
const Repliker repliker[REPLIKLISTOR] = {
	{ 0, REPLIK_TRAPPED, 3, rep_0 },
	{ 0, REPLIK_AFTER_FIRE, 1, rep_1 },
	{ 0, REPLIK_AFTER_POWER, 1, rep_2 },
	{ 0, REPLIK_ROPE, 2, rep_3 },
	{ 0, REPLIK_AFTER_PANO, 1, rep_4 },
	{ 0, REPLIK_WAIT, 4, rep_5 },
	{ 0, REPLIK_BOARD, 3, rep_6 },
	{ 1, REPLIK_TRAPPED, 2, rep_7 },
	{ 1, REPLIK_AFTER_FIRE, 1, rep_8 },
	{ 1, REPLIK_HOLD, 3, rep_9 },
	{ 2, REPLIK_TRAPPED, 2, rep_10 },
	{ 2, REPLIK_AFTER_POWER, 1, rep_11 },
	{ 2, REPLIK_COFFEE, 3, rep_12 },
	{ 3, REPLIK_STAIRS, 3, rep_13 },
	{ 4, REPLIK_TRAPPED, 2, rep_14 },
	{ 4, REPLIK_AFTER_FIRE, 1, rep_15 },
	{ 4, REPLIK_AFTER_STORM, 1, rep_16 },
	{ 4, REPLIK_AFTER_POWER, 1, rep_17 },
	{ 4, REPLIK_ROPE, 2, rep_18 },
	{ 4, REPLIK_AFTER_PANO, 1, rep_19 },
	{ 4, REPLIK_CHAT, 5, rep_20 },
	{ 5, REPLIK_TRAPPED, 2, rep_21 },
	{ 5, REPLIK_AFTER_FIRE, 1, rep_22 },
	{ 5, REPLIK_AFTER_CABLE, 1, rep_23 },
	{ 5, REPLIK_ROPE, 2, rep_24 },
	{ 5, REPLIK_AFTER_PANO, 1, rep_25 },
	{ 5, REPLIK_BUTTONS, 3, rep_26 },
	{ 5, REPLIK_RIDE, 3, rep_27 },
	{ 6, REPLIK_ARRIVE, 2, rep_28 }
};

const Bohag bohag[BOHAG_ANTAL] = {
	{ "kartonger", "flyttkartonger", 0, 30.0, 55.0, "kartonger", 0 },
	{ "lampor", "lampor och tavlor", 0, 10.0, 18.0, "flyttl\214da", 0 },
	{ "tvbank", "en tv-b\212nk", 1, 25.0, 40.0, "flyttl\214da", 0 },
	{ "skrivbord", "ett skrivbord", 1, 30.0, 45.0, "flyttl\214da", 0 },
	{ "byra", "en byr\214", 1, 35.0, 60.0, "flyttl\214da", 0 },
	{ "kyl", "ett kylsk\214p", 1, 55.0, 75.0, "kyl", 0 },
	{ "soffa", "en soffa", 2, 50.0, 85.0, "soffa", 1 },
	{ "hylla", "en bokhylla", 2, 30.0, 50.0, "hylla", 1 },
	{ "sang", "en s\212ng", 2, 40.0, 70.0, "madrass", 1 },
	{ "piano", "ett piano(!)", 3, 200.0, 260.0, "piano", 0 },
	{ "kassaskap", "ett kassask\214p", 3, 180.0, 300.0, "kassaskap", 0 },
};

const Boendetyp boendetyper[BOENDETYPER] = {
	{ "worker", { 8, 6, 5, 2, -1 } },
	{ "child", { 8, -1 } },
	{ "student", { 8, 3, -1 } },
	{ "pensioner", { 8, 6, 4, 9, -1 } },
	{ "vd", { 8, 6, 10, 7, -1 } },
	{ "artist", { 8, 7, 9, -1 } },
};

const char *const personal_rader[PERSONAL][2][PERSONAL_RADER] = {
	{ { "Allt gr\232nt p\214 sk\212rmarna", "H1 har varit flitig i dag", "N\214gon borde sm\232rja L2", "Kaffet har kallnat \320 igen", "Lugnt. N\212stan f\232r lugnt.", 0 }, { "Fem minuter utan larm, tack", "Har n\214gon sett min mugg med kattungarna?", "K\232ttbullar i matl\214dan igen", "Jag h\232r larmet i s\232mnen numera", 0 } },
	{ { "Nattskiftet \320 b\212sta skiftet", "Tyst i schakten", "Var \212r min termos?", "V st\214r och sover igen", "H\232rru Siv, vaken?", 0 }, { "Mackor med leverpastej, minsann", "Bara en kort tupplur\311", "Tre timmar kvar till Gun-Britt", 0 } },
	{ { "Bra bild, bra bild!", "Zooma, zooma\311", "Den h\212r ska till kv\212llsnyheterna", "Var \212r action n\212r man beh\232ver den?", "Kamera tv\214 \320 nu!", 0 }, { "Ahlgrens bilar eller Kexchoklad?", "Automaten \214t min femkrona!", "Snabbt nu \320 kameran sk\232ter sig sj\212lv", "Gun-Britt, du har v\212l koll?", 0 } },
	{ { "Natten \212r min", "Sk\212rm fyra flimrar igen", "Inget r\232r sig. Bra.", "Rune snarkar\311", "Ett ensamt f\232nster lyser p\214 13", 0 }, { "D\212r g\214r sista t\214get", "Sk\232nt med lite frisk luft", "Perrongen \212r s\214 tom p\214 natten", "En macka och en kopp te", 0 } },
	{ { "V\212lkommen till Tornet!", "Hissarna finns till h\232ger", "Har du bokat tid?", "Skriv p\214 bes\232kslistan, tack", "Vem ska du tr\212ffa?", "Tornet, Berit, god dag!", 0 }, { "En latte med extra skum, tack", "\200ntligen sitta ner", "Telefonen f\214r ringa en stund", "Vilken utsikt h\212rifr\214n!", 0 } },
	{ { "Skrubba, skrubba\311", "Fl\212ckfritt!", "Titta inte ner, Hasse", "Vem har kladdat p\214 trettonde v\214ningen?", "F\232nster nummer femtusen\311", 0 }, { "Termoskaffe smakar b\212st p\214 taket", "Korv med br\232d och senap, tack", "Bl\214ser det upp f\214r jag g\214 hem", "Mina armar, mina armar\311", 0 } },
	{ { "Pannan g\214r som en klocka", "Var \212r skiftnyckeln?", "1,4 bar \320 fint s\214", "Det knackar i r\232ren igen", "Den h\212r pannan \212r \212ldre \212n jag", 0 }, { "Ett lysr\232r till\311", "Den d\212r d\232rren har knarrat sen -87", "Wienerbr\232d, \212ntligen", "Vem har l\214nat min stege?", 0 } },
	{ { "Sakta i backarna!", "Akta pianot!", "Lite till \311 STOPP!", "Rulla, rulla!", "H\232rru balken, mer slack!", 0 }, { 0 } },
	{ { "Det \212r rundvisning i dag \320 kan jag hj\212lpa till?", "Hur funkar den h\212r telefonen?", "Tornet, Kicki \311 nej, receptionen \311 god dag!", "Vilken knapp var det nu?", "Skriv p\214 listan, tack!", 0 }, { 0 } },
	{ { "God kv\212ll och v\212lkommen till Tornet!", "Sent ute i kv\212ll?", "Skriv p\214 kv\212llslistan, tack", "Tornet, Yvonne, god kv\212ll!", "Hissarna g\214r hela natten", 0 }, { "Bara en Japp, sedan tillbaka", "S\214 tyst huset \212r p\214 natten", "Te och kn\212ckebr\232d \320 nattens lyx", "Snart kommer Berit och tar \232ver", 0 } },
};

const char *const gag_tema[TEMA_ANTAL][GAG_RADER] = {
	{ 0 },   /* - */
	{ 0 },   /* station */
	{ "Var parkerade jag nu?", 0 },   /* garage */
	{ "Paket till v\214ning 9!", "Var \212r f\232ljesedeln?", 0 },   /* dock */
	{ 0 },   /* lobby */
	{ "Gapa stooort!", "Det k\212nns bara lite\311", "Gl\232m inte tandtr\214den!", 0 },   /* dentist */
	{ "Det \212r ingen bugg \320 det \212r en feature!", "En bana till\311", "Vem skrev \232ver min sparfil?", 0 },   /* game */
	{ "T\212nk utanf\232r boxen!", "Mer neonrosa!", "Kunden vill ha en delfin i filmen", 0 },   /* ad */
	{ "Inv\212ndning!", "Enligt paragraf 12\311", "Faktureras per kvart", 0 },   /* law */
	{ "R\212ntan \212r 7 %!", "Ta en nummerlapp, tack", "I tre exemplar!", 0 },   /* bank */
	{ "Vilken utsikt!", "En latte, tack", "Byter hiss h\212r \320 smart!", 0 },   /* sky */
	{ "Ni lyssnar p\214 Kanal 97!", "Ring in och t\212vla!", "N\212sta l\214t \212r en riktig d\212nga!", 0 },   /* radio */
	{ "Och KN\200LYFT!", "K\212nn hur det br\212nner!", "Fem till!", 0 },   /* aerobic */
	{ "Har du testat att starta om?", "Modemet piper konstigt\311", "Y2K blir lugnt\311 va?", 0 },   /* server */
	{ "Vilken fin pudel!", "Vem sl\212ppte ut taxen?", "Vov!", 0 },   /* spa */
	{ "Det borde inte bubbla s\214\311", "Eureka!", "Varf\232r gl\232der den?", 0 },   /* lab */
	{ "Vad blir det till middag?", "Var \212r fj\212rrkontrollen?", "Dags att vattna blommorna", "Spelar in p\214 video!", "Mamma, f\214r jag spela Nintendo?", 0 },   /* apartments */
	{ "Vilken utsikt!", "Tomaterna v\212xer s\214 det knakar", "Kolla, en helikopter!", 0 },   /* roof */
};
const char *const gag_vanlig[GAG_RADER] = { "Har n\214gon sett min h\212ftapparat?", "Snart fredag!", "Vem tog min yoghurt?!", "Kopiatorn har papperstrassel IGEN", "Min Tamagotchi \212r hungrig", "Har du f\214tt mitt fax?", "Kaffet \212r slut!", 0 };
const char *const gag_roll[ROLL_ANTAL][GAG_RADER] = {
	{ 0 },   /* - */
	{ "Ett lysr\232r till\311", "Det knarrar i den h\212r d\232rren", "Var \212r skiftnyckeln?", "Pannan ska ses \232ver i morgon", 0 },   /* vaktmästare */
	{ "Ni lyssnar p\214 Kanal 97!", "N\212sta l\214t \212r en riktig d\212nga!", "Ring in och \232nska!", "Klockan \212r mycket \320 stanna kvar!", 0 },   /* nattdj */
	{ "Har du testat att starta om?", "Modemet piper igen", "Kaffe nummer fem", "Servern lever \320 \212n s\214 l\212nge", 0 },   /* nattekniker */
	{ 0 },   /* driftchef */
	{ 0 },   /* bildproducent */
	{ 0 },   /* receptionist */
	{ 0 },   /* fönsterputsare */
	{ 0 },   /* lastare */
	{ 0 },   /* vikarie */
	{ 0 },   /* kvällsvärd */
	{ "Allt lugnt p\214 min runda", "Vem l\212mnade d\232rren ol\214st?", "Ficklampan beh\232ver nya batterier", "Klockan tre \320 dags f\232r n\212sta runda", 0 },   /* väktare */
	{ "Vem har tappat konfetti h\212r?", "Torka f\232tterna!", "Dammsugaren l\214ter konstigt", "Tre papperskorgar kvar", 0 },   /* städare */
	{ "Paket till v\214ning nio!", "Kvittera h\212r, tack", "Var ligger 402?", 0 },   /* bud */
	{ "Den h\212r bromsen har sett b\212ttre dagar", "Var \212r tretton-nyckeln?", "Sm\232rj, sm\232rj", "Vem har tryckt p\214 alla knappar?!", 0 },   /* hisstekniker */
	{ "PIVOT!", "Lyft med benen!", "Vem packar b\232cker i en enda l\214da?!", "Ett, tv\214, tre \320 LYFT!", 0 },   /* flyttgubbe */
	{ "F\232rsiktigt med b\214ren", "Ta det lugnt, vi \212r h\212r nu", "Puls och andning \320 bra", 0 },   /* ambulans */
	{ "Det h\212r ska rapporteras", "Vem servade den h\212r senast?", "Linorna ska bytas var tionde \214r!", "Jag vill se loggboken", 0 },   /* arbetsledare */
	{ 0 },   /* rånare */
	{ "Ur v\212gen!", "R\232kdykare p\214 v\212g upp", "Sl\212ckt h\212r \320 vidare!", 0 },   /* brandman */
	{ 0 },   /* räddare */
	{ 0 },   /* hund */
	{ 0 },   /* hundfrisör */
};
const char gag_roll_har[ROLL_ANTAL] = { 0, 1, 1, 1, 0, 0, 0, 0, 1, 0, 0, 1, 1, 1, 1, 1, 1, 1, 0, 1, 0, 0, 0 };
const char *const gag_uppdrag[5][GAG_RADER] = { { 0 }, { "Huvudkranen \320 var \212r den nu igen?", "Medsols eller motsols\311", "Det forsar!", "Hinkar! N\214gon!", 0 }, { 0 }, { "Hit med dig, vovven!", "Fifi! FIFI!", "N\214gon har sett en pudel?", "Den \212r snabbare \212n den ser ut", 0 }, { "H\214ll i dig, Hasse!", "Den h\212r veven har inte r\232rts sen -79", "En v\214ning till\311", "Hasse, sluta vinka och h\214ll i dig!", 0 } };
const char *const gag_fast[GAG_RADER] = { "HALL\201! Kan n\214n ringa n\214n?", "Jag har i alla fall utsikt\311", "Titta inte ner, Hasse", "F\232nstren p\214 13:an \212r skinande rena nu iaf!", "Kaffe vore inte fel nu", 0 };
