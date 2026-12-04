#include "menu_bar.h"

/* The menus as WARLORD2.EXE 1.02a holds them: titles and Alt keys at DS
 * 0x1af0, item texts from DS 0x18e4 on, and item commands, bits and keys at
 * DS 0x17ac. */
#define SEP {"%", NULL, 0, 0}

const W2cMenuDef w2c_menus[W2C_MENUS] = {
    {"SSG", 0x11e, 1, {{"About Warlords II", NULL, 497, '?'}}},
    {"Game", 0x121, 11, {{"Settings", "alt X", 498, 0x12d}, {"Shortcuts", "alt U", 499, 0x116}, SEP,
                         {"New game", "alt N", 500, 0x131}, {"Save game", "alt S", 501, 0x11f},
                         {"Load game", "alt L", 502, 0x126}, SEP, {"Save map", "alt M", 503, 0x132},
                         {"Load map", "alt Z", 504, 0x12c}, SEP, {"Quit", "^Q", 505, 17}}},
    {"Order", 0x118, 6, {{"Fight Order", "i", 506, 'i'}, {"Move All", "m", 507, 'm'},
                         {"Disband", "q", 508, 'q'}, {"Signpost", "x", 519, 'x'}, SEP,
                         {"Resign", "r", 509, 'r'}}},
    {"Report", 0x113, 9, {{"Army", "a", 510, 'a'}, {"City", "k", 511, 'k'}, {"Gold", "g", 512, 'g'},
                          {"Production", "n", 513, 'n'}, {"Winning", "w", 514, 'w'}, SEP,
                          {"Diplomacy", "d", 515, 'd'}, SEP, {"Quest", "=", 516, '='}}},
    {"Hero", 0x123, 4, {{"Inspect", ",", 517, ','}, {"Plant Flag", "f", 518, 'f'},
                        {"Levels", "u", 520, 'u'}, {"Search", "z", 521, 'z'}}},
    {"View", 0x12f, 9, {{"Army Bonus", "o", 522, 'o'}, {"Items", "t", 523, 't'}, SEP,
                        {"Build", "b", 524, 'b'}, {"Cities", "c", 525, 'c'},
                        {"Production", "p", 526, 'p'}, {"Vectoring", "v", 527, 'v'},
                        {"Ruins", ".", 528, '.'}, {"Stack", "s", 529, 's'}}},
    {"History", 0x115, 6, {{"City", "h", 530, 'h'}, {"Events", "e", 531, 'e'}, {"Gold", "j", 532, 'j'},
                           {"Winners", "y", 533, 'y'}, SEP, {"Triumphs", "l", 534, 'l'}}},
    {"Turn", 0x114, 1, {{"End Turn", "alt E", 535, 0x112}}},
};
