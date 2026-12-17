#ifndef W2D_LANE10_CALLS_H
#define W2D_LANE10_CALLS_H

#include "block_hooks.h"

W2D_CALLEE(void, w2d_l10_formatPath, (uint8_t *path, uint32_t format, uint32_t text)); /* 1000:5506 */
W2D_CALLEE(void, w2d_l10_formatDrive, (uint8_t *path, uint32_t format, int16_t drive)); /* 1000:5506 */
W2D_CALLEE(int16_t, w2d_l10_openFile, (uint8_t *path, uint16_t mode)); /* 1f05:02e9 */
W2D_CALLEE(int16_t, w2d_l10_readFile, (int16_t fd, uint8_t *record, uint16_t size)); /* 1f05:0310 */
W2D_CALLEE(void, w2d_l10_writeFile, (int16_t fd, uint8_t *record, uint16_t size)); /* 1f05:0481 */
W2D_CALLEE(void, w2d_l10_closeFile, (int16_t fd)); /* 1f05:0300 */
W2D_CALLEE(int16_t, w2d_l10_exists, (uint8_t *path)); /* 1f05:02b3 */
W2D_CALLEE(int16_t, w2d_l10_fileTime, (int16_t fd, uint32_t *stamp)); /* 1000:246f */
W2D_CALLEE(void, w2d_l10_deleteFile, (uint32_t path)); /* 1f05:04bd */
W2D_CALLEE(void, w2d_l10_copyFile, (uint32_t from, uint32_t to)); /* 1f05:080a */
W2D_CALLEE(int16_t, w2d_l10_compareNames, (uint8_t *left, uint8_t *right)); /* 1000:5701 */
W2D_CALLEE(void, w2d_l10_choose, (uint32_t row, uint32_t select, uint32_t title)); /* 98ae:0000 */
W2D_CALLEE(void, w2d_l10_copyName, (uint8_t *dest, uint8_t *src)); /* 1000:5632 */
W2D_CALLEE(void, w2d_l10_notify, (void)); /* 1b94:0211 */
W2D_CALLEE(int16_t, w2d_l10_openArmy, (void)); /* 8003:02df */
W2D_CALLEE(uint8_t, w2d_l10_nextArmy, (int16_t fd, uint8_t *record)); /* 8003:031f */
W2D_CALLEE(uint8_t, w2d_l10_readArmy, (int16_t index, uint8_t *record)); /* 8003:025f */
W2D_CALLEE(int16_t, w2d_l10_openCity, (void)); /* 804d:02df */
W2D_CALLEE(uint8_t, w2d_l10_nextCity, (int16_t fd, uint8_t *record)); /* 804d:031f */
W2D_CALLEE(uint8_t, w2d_l10_readCity, (int16_t index, uint8_t *record)); /* 804d:025f */
W2D_CALLEE(int16_t, w2d_l10_openShield, (void)); /* 8153:02df */
W2D_CALLEE(uint8_t, w2d_l10_nextShield, (int16_t fd, uint8_t *record)); /* 8153:031f */
W2D_CALLEE(uint8_t, w2d_l10_readShield, (int16_t index, uint8_t *record)); /* 8153:025f */
W2D_CALLEE(int16_t, w2d_l10_openTerrain, (void)); /* 819a:03ec */
W2D_CALLEE(uint8_t, w2d_l10_nextTerrain, (int16_t fd, uint8_t *record)); /* 819a:042c */
W2D_CALLEE(uint8_t, w2d_l10_readTerrain, (int16_t index, uint8_t *record)); /* 819a:025f */
W2D_CALLEE(int16_t, w2d_l10_openNamed, (uint32_t path, uint16_t mode)); /* 1f05:02e9 */
W2D_CALLEE(int16_t, w2d_l10_namedExists, (uint32_t path)); /* 1f05:02b3 */
W2D_CALLEE(void, w2d_l10_dialog, (int16_t id, uint32_t phase, uint32_t draw, uint32_t event, uint32_t legal, uint32_t cursor)); /* 1e2b:0000 */
W2D_CALLEE(void, w2d_l10_close, (void)); /* 1e2b:0205 */
W2D_CALLEE(void, w2d_l10_button, (int16_t id, int16_t state)); /* 1cf2:068b */
W2D_CALLEE(void, w2d_l10_refresh, (void)); /* 26a9:0005 */
W2D_CALLEE(void, w2d_l10_cursor, (int16_t id)); /* 23f9:0045 */
W2D_CALLEE(void, w2d_l10_capture, (void)); /* 91a2:0e07 */
W2D_CALLEE(void, w2d_l10_shadow, (int16_t id)); /* b15b:0000 */
W2D_CALLEE(void, w2d_l10_hide, (int16_t id)); /* 253f:0b70 */
W2D_CALLEE(void, w2d_l10_show, (int16_t id)); /* 253f:0c12 */
W2D_CALLEE(void, w2d_l10_quote, (void)); /* b18b:03d7 */
W2D_CALLEE(void, w2d_l10_setText, (int16_t id, uint8_t *text)); /* 295e:059f */
W2D_CALLEE(void, w2d_l10_setLiteral, (int16_t id, uint32_t text)); /* 295e:059f */
W2D_CALLEE(void, w2d_l10_formatNumber, (uint8_t *text, uint32_t format, int16_t n)); /* 1000:5506 */
W2D_CALLEE(void, w2d_l10_formatVersion, (uint8_t *text, uint32_t format, uint32_t version, int16_t n)); /* 1000:5506 */
W2D_CALLEE(void, w2d_l10_bitmap, (int16_t id, uint8_t *path)); /* 19c6:0ae8 */
W2D_CALLEE(uint8_t, w2d_l10_resourceExists, (int16_t group, uint8_t *path)); /* 1605:08cc */
W2D_CALLEE(int16_t, w2d_l10_openResource, (int16_t group, uint8_t *path, uint16_t flags)); /* 1605:07e9 */
W2D_CALLEE(int16_t, w2d_l10_upper, (int16_t c)); /* 1000:324a */
W2D_CALLEE(void, w2d_l10_infoSets, (void)); /* 63fe:0279 */
W2D_CALLEE(uint8_t, w2d_l10_readScenario, (int16_t index, uint8_t *record)); /* 80ea:0595 */
W2D_CALLEE(int16_t, w2d_l10_openScenario, (void)); /* 80ea:0614 */
W2D_CALLEE(uint8_t, w2d_l10_nextScenario, (int16_t fd, uint8_t *record)); /* 80ea:0654 */
W2D_CALLEE(void, w2d_l10_resetList, (int16_t id)); /* 2175:0614 */
W2D_CALLEE(void, w2d_l10_append, (int16_t id, uint8_t *record)); /* 2175:0823 */
W2D_CALLEE(void, w2d_l10_finishList, (int16_t id, uint32_t text)); /* 2175:06f6 */
W2D_CALLEE(void, w2d_l10_selection, (int16_t id, int16_t row)); /* 2175:0bbd */
W2D_CALLEE(void, w2d_l10_top, (int16_t id, int16_t row)); /* 2175:097a */
W2D_CALLEE(void, w2d_l10_stats, (void)); /* 9b3e:0113 */
W2D_CALLEE(void, w2d_l10_select, (int16_t index)); /* 9b3e:01ec */
W2D_CALLEE(void, w2d_l10_accept, (void)); /* 9b3e:0209 */
W2D_CALLEE(void, w2d_l10_message, (uint32_t text, uint32_t caption)); /* bec9:0000 */
W2D_CALLEE(void, w2d_l10_change, (int16_t index)); /* b18b:07bb */
W2D_CALLEE(void, w2d_l10_newGame, (int16_t fresh, int16_t read, int16_t kind)); /* ac2b:0aea */
W2D_CALLEE(void, w2d_l10_announce, (uint8_t *record, int16_t a, int16_t b)); /* b9e0:0158 */
W2D_CALLEE(void, w2d_l10_startup, (int16_t fresh)); /* b18b:0000 */
W2D_CALLEE(int16_t, w2d_l10_peers, (void)); /* 1def:0049 */
W2D_CALLEE(int16_t, w2d_l10_player, (void)); /* 1def:0060 */
W2D_CALLEE(uint32_t, w2d_l10_text, (int16_t bank, int16_t group, int16_t item)); /* 32a2:0141 */
W2D_CALLEE(void, w2d_l10_notifyReady, (void)); /* ac2b:12cc */
W2D_CALLEE(void, w2d_l10_image, (int16_t id, int16_t value)); /* 20a8:085a */
W2D_CALLEE(void, w2d_l10_playerLabel, (int16_t id, uint32_t format, int16_t number, int16_t total)); /* 295e:07c9 */
W2D_CALLEE(void, w2d_l10_ratingLabel, (int16_t id, uint32_t format, int16_t rating)); /* 295e:07c9 */
W2D_CALLEE(int16_t, w2d_l10_rating, (void)); /* ac2b:16e8 */
W2D_CALLEE(void, w2d_l10_levelAnim, (int16_t side, int16_t oldLevel, int16_t newLevel)); /* ac2b:1a35 */
W2D_CALLEE(void, w2d_l10_restore, (int16_t x, int16_t y, int16_t right, int16_t bottom)); /* 2929:01bf */
W2D_CALLEE(void, w2d_l10_redraw, (void)); /* ac2b:1545 */
W2D_CALLEE(void, w2d_l10_position, (int16_t icon, int16_t *x, int16_t *y)); /* 20a8:0977 */
W2D_CALLEE(void, w2d_l10_blit, (int16_t image, int16_t sx, int16_t sy, int16_t width, int16_t height, int16_t x, int16_t y)); /* 19c6:0088 */
W2D_CALLEE(void, w2d_l10_wait, (int16_t ticks)); /* 2b31:005e */
W2D_CALLEE(void, w2d_l10_saveOptions, (void)); /* ac2b:10db */
W2D_CALLEE(void, w2d_l10_chord, (void)); /* ae5a:07d2 */
W2D_CALLEE(void, w2d_l10_cue, (int16_t track)); /* ae5a:01db */
W2D_CALLEE(void, w2d_l10_resetPlans, (void)); /* 654d:065d */
W2D_CALLEE(void, w2d_l10_begin, (int16_t fresh)); /* 91a2:0000 */
W2D_CALLEE(void, w2d_l10_initSetup, (void)); /* bb3d:135f */
W2D_CALLEE(void, w2d_l10_loadSets, (void)); /* 9bca:0000 */
W2D_CALLEE(void, w2d_l10_loadArt, (void)); /* 9bca:009c */
W2D_CALLEE(uint8_t, w2d_l10_loadScenario, (int16_t progress)); /* ac2b:0bf2 */
W2D_CALLEE(void, w2d_l10_page, (int16_t group, uint32_t name)); /* 896e:0000 */
W2D_CALLEE(void, w2d_l10_loadOptions, (void)); /* ac2b:0efb */
W2D_CALLEE(void, w2d_l10_send, (int16_t type, uint32_t data, int16_t size)); /* 1def:0074 */
W2D_CALLEE(void, w2d_l10_setupScreen, (void)); /* ac2b:0000 */
W2D_CALLEE(void, w2d_l10_palette, (int16_t group, int16_t id, uint32_t buffer)); /* 1605:0a4c */
W2D_CALLEE(void, w2d_l10_screen, (int16_t id, uint32_t phase, uint32_t draw, uint32_t event, uint32_t legal, uint32_t cursor)); /* 2929:000f */
W2D_CALLEE(void, w2d_l10_menuItem, (int16_t id, int16_t enabled)); /* 2309:02f0 */
W2D_CALLEE(void, w2d_l10_menu, (int16_t id, int16_t enabled)); /* 2309:02ae */
W2D_CALLEE(int16_t, w2d_l10_saveCount, (int16_t maps)); /* 7ee9:1044 */
W2D_CALLEE(void, w2d_l10_bar, (int16_t redraw)); /* 2309:058e */
W2D_CALLEE(void, w2d_l10_prepare, (int16_t state)); /* bebe:0000 */
W2D_CALLEE(void, w2d_l10_panels, (void)); /* ac2b:14da */
W2D_CALLEE(void, w2d_l10_flush, (void)); /* 1eba:035c */
W2D_CALLEE(void, w2d_l10_clear, (void)); /* 1eba:0465 */
W2D_CALLEE(void, w2d_l10_formatPair, (uint8_t *path, uint32_t format, uint32_t first, uint32_t second)); /* 1000:5506 */
W2D_CALLEE(void, w2d_l10_formatError, (uint8_t *message, uint32_t format, uint8_t *path)); /* 1000:5506 */
W2D_CALLEE(void, w2d_l10_reportError, (uint32_t title, uint8_t *message)); /* bec9:0000 */
W2D_CALLEE(int16_t, w2d_l10_readBank, (int16_t fd, uint32_t dest, uint16_t size)); /* 1f05:0310 */
W2D_CALLEE(void, w2d_l10_newscen, (void)); /* 9b3e:0000 */
W2D_CALLEE(void, w2d_l10_random, (void)); /* a304:0000 */
W2D_CALLEE(void, w2d_l10_about, (void)); /* 63fe:0000 */
W2D_CALLEE(void, w2d_l10_settings, (void)); /* b4e1:0000 */
W2D_CALLEE(void, w2d_l10_shortcuts, (int16_t page)); /* 970d:0000 */
W2D_CALLEE(void, w2d_l10_load, (int16_t maps)); /* 7ee9:0183 */
W2D_CALLEE(void, w2d_l10_quit, (void)); /* 7ee9:0000 */
W2D_CALLEE(int16_t, w2d_l10_command, (int16_t item)); /* b18b:06b3 */
W2D_CALLEE(void, w2d_l10_help, (int16_t screen, int16_t *event)); /* 1605:1556 */
W2D_CALLEE(uint8_t, w2d_l10_edit, (uint32_t title, uint32_t line1, uint32_t line2, uint8_t *value, int16_t flag, int16_t limit, int16_t width)); /* bec9:01d3 */
W2D_CALLEE(void, w2d_l10_lower, (uint8_t *name)); /* 1000:5761 */
W2D_CALLEE(uint16_t, w2d_l10_length, (uint8_t *name)); /* 1000:5742 */
W2D_CALLEE(void, w2d_l10_sendName, (int16_t type, uint8_t *name, int16_t size)); /* 1def:0074 */
W2D_CALLEE(uint8_t, w2d_l10_playing, (void)); /* 1a7f:0575 */
W2D_CALLEE(void, w2d_l10_music, (int16_t cue)); /* ae5a:0000 */
W2D_CALLEE(int16_t, w2d_l10_equals, (uint8_t *value, uint32_t other)); /* 1000:5602 */
W2D_CALLEE(void, w2d_l10_transparent, (int16_t image, int16_t sx, int16_t sy, int16_t width, int16_t height, int16_t x, int16_t y)); /* 19c6:0114 */
W2D_CALLEE(void, w2d_l10_drawText, (int16_t font, int16_t x, int16_t y, uint8_t *text, int16_t a, int16_t b, int16_t c, int16_t d, int16_t e)); /* 200e:024c */
W2D_CALLEE(void, w2d_l10_mark, (int16_t id)); /* 20a8:00d7 */
W2D_CALLEE(void, w2d_l10_icons, (void)); /* 20a8:0207 */
W2D_CALLEE(int16_t, w2d_l10_dice, (int16_t count, int16_t sides, int16_t add)); /* 1bb7:0676 */
W2D_CALLEE(void, w2d_l10_resource, (int16_t group, uint32_t name, uint32_t dest)); /* 1605:09f0 */
W2D_CALLEE(uint32_t, w2d_l10_openQuote, (uint32_t box, int16_t font, uint32_t archive, uint32_t name, int16_t a, int16_t b, int16_t c, int16_t d, int16_t e, int16_t f, int16_t g, int16_t h, int16_t i)); /* bf0b:0000 */
W2D_CALLEE(void, w2d_l10_placeQuote, (uint32_t box, int16_t x, int16_t y, int16_t width, int16_t height)); /* bf0b:049e */
W2D_CALLEE(void, w2d_l10_layoutQuote, (uint32_t box)); /* bf0b:15c5 */
W2D_CALLEE(void, w2d_l10_drawQuote, (uint32_t box)); /* bf0b:1639 */
W2D_CALLEE(void, w2d_l10_closeQuote, (uint32_t box)); /* bf0b:0423 */
W2D_CALLEE(uint8_t, w2d_l10_readDefault, (int16_t index, uint8_t *record)); /* b18b:08a7 */
W2D_CALLEE(void, w2d_l10_preview, (void)); /* b18b:0761 */
W2D_CALLEE(void, w2d_l10_prepareFiles, (void)); /* b8b3:04b2 */
W2D_CALLEE(void, w2d_l10_mergeScenario, (uint32_t *cd, uint32_t *local)); /* 80ea:0000 */
W2D_CALLEE(void, w2d_l10_mergeOther, (void)); /* 8094:0000 */
W2D_CALLEE(void, w2d_l10_mergeArmy, (uint32_t *cd, uint32_t *local)); /* 8003:0000 */
W2D_CALLEE(void, w2d_l10_mergeCity, (uint32_t *cd, uint32_t *local)); /* 804d:0000 */
W2D_CALLEE(void, w2d_l10_mergeShield, (uint32_t *cd, uint32_t *local)); /* 8153:0000 */
W2D_CALLEE(void, w2d_l10_mergeTerrain, (uint32_t *cd, uint32_t *local)); /* 819a:0000 */
W2D_CALLEE(void, w2d_l10_title, (void)); /* b18b:0710 */
W2D_CALLEE(void, w2d_l10_update, (void)); /* b77b:0eae */
W2D_CALLEE(uint8_t, w2d_l10_connect, (void)); /* 986f:0000 */
W2D_CALLEE(void, w2d_l10_hideButton, (int16_t id)); /* 1cf2:06eb */
W2D_CALLEE(void, w2d_l10_stringState, (int16_t id)); /* 295e:000d */
W2D_CALLEE(uint8_t, w2d_l10_matches, (int16_t preset, uint32_t options)); /* ac2b:123a */
W2D_CALLEE(void, w2d_l10_preset, (int16_t preset, uint32_t options)); /* ac2b:1217 */
W2D_CALLEE(void, w2d_l10_options, (uint32_t options)); /* 9b74:0000 */
W2D_CALLEE(uint8_t, w2d_l10_terrain, (uint8_t *descriptor, uint8_t *name)); /* 819a:02df */
W2D_CALLEE(void, w2d_l10_formatFolder, (uint8_t *path, uint32_t format, uint8_t *folder)); /* 1000:5506 */
W2D_CALLEE(void, w2d_l10_defaultName, (uint8_t *name, uint32_t value)); /* 1000:5632 */
W2D_CALLEE(uint32_t, w2d_l10_lengthFile, (int16_t fd)); /* 1f05:04af */
W2D_CALLEE(int16_t, w2d_l10_findFirst, (uint8_t *pattern, uint16_t attributes, uint8_t *find)); /* 1000:2316 */
W2D_CALLEE(int16_t, w2d_l10_findNext, (uint8_t *find)); /* 1000:2349 */
W2D_CALLEE(void, w2d_l10_upperName, (uint8_t *name)); /* 1000:5832 */
W2D_CALLEE(int16_t, w2d_l10_compareData, (uint8_t *name, uint32_t data)); /* 1000:5701 */
W2D_CALLEE(void, w2d_l10_appendScenario, (uint8_t *path)); /* 80ea:0429 */
W2D_CALLEE(int16_t, w2d_l10_scan, (uint32_t root)); /* 80ea:0331 */
W2D_CALLEE(void, w2d_l10_sort, (int32_t low, int32_t high, uint32_t swap, uint32_t compare)); /* 9faa:0000 */
W2D_CALLEE(void, w2d_l10_writeBank, (int16_t fd, uint32_t frame, uint16_t bytes)); /* 1f05:0481 */
W2D_CALLEE(int16_t, w2d_l10_compareKeys, (int32_t left, int32_t right)); /* 80ea:0523 */
W2D_CALLEE(void, w2d_l10_swapKeys, (int32_t left, int32_t right)); /* 80ea:049d */
W2D_CALLEE(void, w2d_l10_progressText, (uint32_t title, uint32_t first, uint32_t second, uint32_t third, uint32_t fourth, uint32_t tail, uint32_t end)); /* a95a:00d5 */
W2D_CALLEE(void, w2d_l10_progressStart, (void)); /* a7d1:020f */
W2D_CALLEE(void, w2d_l10_progressValue, (int16_t percent)); /* a7d1:0214 */
W2D_CALLEE(void, w2d_l10_prepareUnits, (void)); /* 9d28:1138 */
W2D_CALLEE(void, w2d_l10_finishUnits, (void)); /* 9d28:12d6 */
W2D_CALLEE(uint8_t, w2d_l10_layers, (void)); /* ac2b:0e01 */
W2D_CALLEE(void, w2d_l10_strategyArt, (void)); /* b21f:271f */

#endif
