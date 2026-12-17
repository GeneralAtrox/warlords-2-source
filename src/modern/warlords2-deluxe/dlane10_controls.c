#include "dlane10_setup.h"

static void pair_buttons(int16_t off, int16_t on, int enabled, int16_t state)
{
    W2D_CALL(w2d_l10_hideButton)(enabled ? off : on);
    W2D_CALL(w2d_l10_button)(enabled ? on : off, state);
}

static int16_t side_locked(int i, uint8_t network, const int16_t *control,
                           const int16_t *mode, const uint8_t *owners)
{
    if (control[i]) return mode[i] == 3 ? 2 : 0;
    return network && owners[20 * i] != W2D_CALL(w2d_l10_player)() ? 2 : 0;
}

void w2d_setupLegal(const uint8_t *pending, const uint8_t *network, const int16_t *mail,
                    const int16_t *greatest, const int16_t *present, const int16_t *control,
                    const int16_t *mode, const int16_t *enhance, const uint8_t *owners)
{
    int locked = !pending[W2D_CALL(w2d_l10_player)()];
    W2D_CALL(w2d_l10_button)(4, locked ? 2 : 0);
    if (*network) W2D_CALL(w2d_l10_button)(40, 2);
    else {
        pair_buttons(40, 41, *mail, 0);
        W2D_CALL(w2d_l10_stringState)(11);
    }

    int canBegin = 0;
    for (int i = 0; i < 8; ++i) {
        if (!present[i]) continue;
        if (!*network) {
            if (mode[i] != 3) canBegin = 1;
        } else if (!control[i] && owners[i * 20] == W2D_CALL(w2d_l10_player)()) canBegin = 1;
    }
    W2D_CALL(w2d_l10_button)(5, canBegin && (!*network || !locked) ? 0 : 2);
    for (int16_t preset = 0; preset < 3; ++preset) {
        int16_t look = locked ? 2 : W2D_CALL(w2d_l10_matches)(preset, L10_DS(0x288b)) ? 10 : 0;
        W2D_CALL(w2d_l10_button)((int16_t)(preset + 1), look);
    }
    pair_buttons(38, 39, !locked && *greatest, locked ? 2 : 0);
    W2D_CALL(w2d_l10_stringState)(12);
    for (int16_t i = 0; i < 8; ++i) {
        int16_t name = (int16_t)(6 + i), level = (int16_t)(30 + i);
        int16_t off = (int16_t)(14 + i), on = (int16_t)(22 + i);
        if (!present[i] || locked) {
            W2D_CALL(w2d_l10_hideButton)(on);
            W2D_CALL(w2d_l10_button)(name, 2);
            W2D_CALL(w2d_l10_button)(level, 2);
            W2D_CALL(w2d_l10_button)(off, 2);
            continue;
        }
        int enabled = enhance[i] && (!control[i] || mode[i] != 3);
        pair_buttons(off, on, enabled, side_locked(i, *network, control, mode, owners));
        W2D_CALL(w2d_l10_stringState)((int16_t)(3 + i));
        W2D_CALL(w2d_l10_button)(name, side_locked(i, *network, control, mode, owners));
        W2D_CALL(w2d_l10_button)(level, control[i] ? 0 : side_locked(i, *network, control, mode, owners));
    }
    W2D_CALL(w2d_l10_refresh)();
}

static void restore_side(int i)
{
    int16_t x = i < 4 ? 34 : 221, y = (int16_t)(71 + i % 4 * 92);
    W2D_CALL(w2d_l10_restore)(x, y, (int16_t)(x + 40), (int16_t)(y + 40));
}

static void setup_command(int item)
{
    switch (item) {
    case 1: W2D_CALL(w2d_l10_about)(); break;
    case 3: W2D_CALL(w2d_l10_settings)(); break;
    case 6: W2D_CALL(w2d_l10_shortcuts)(0); break;
    case 7: W2D_CALL(w2d_l10_send)(66, 0, 0); break;
    case 10: W2D_CALL(w2d_l10_load)(0); break;
    case 11: W2D_CALL(w2d_l10_load)(1); break;
    case 12: W2D_CALL(w2d_l10_quit)(); break;
    }
}

static int16_t next_level(int side, uint8_t network, const int16_t *control, const int16_t *mode,
                          const int16_t *present, const uint8_t *owners)
{
    if (!control[side]) return 1;
    if (mode[side] != 3) return (int16_t)(mode[side] + 2);
    if (network) {
        for (int i = 0; i < 8; ++i)
            if (present[i] && !control[i] && owners[20 * i] == W2D_CALL(w2d_l10_player)()) return 1;
    }
    return 0;
}

int16_t w2d_setupEvent(int16_t *event, uint8_t *busy, const uint8_t *network, int16_t *mail,
                       const int16_t *present, const int16_t *mode, const int16_t *control,
                       const int16_t *enhance, const uint8_t *owners, uint8_t *names,
                       uint8_t *dirty, int16_t *lastMode, int16_t *lastControl, uint8_t *lastEnhance,
                       int16_t *message, int16_t *value, int16_t *rename)
{
    int id = event[1], changed = 0;
    if (*busy) return 0;
    for (int i = 0; i < 8; ++i) {
        if (dirty[i]) {
            dirty[i] = 0;
            changed = 1;
        }
        if (control[i] != lastControl[i] || mode[i] != lastMode[i]) {
            restore_side(i);
            changed = 1;
        }
        if (lastEnhance[i] != enhance[i]) {
            if (control[i] == 1) restore_side(i);
            changed = 1;
        }
        lastControl[i] = control[i];
        lastMode[i] = mode[i];
        lastEnhance[i] = (uint8_t)enhance[i];
    }
    if (changed) W2D_CALL(w2d_l10_redraw)();
    switch (event[0]) {
    case 5:
        if (id == 0xf1) W2D_CALL(w2d_l10_capture)();
        break;
    case 10:
        setup_command(id);
        break;
    case 18:
        W2D_CALL(w2d_l10_help)(-3, event);
        break;
    case 9:
        if (id >= 1 && id <= 3) {
            W2D_CALL(w2d_l10_preset)((int16_t)(id - 1), L10_DS(0x288b));
            W2D_CALL(w2d_l10_send)(67, L10_DS(0x288b), 11);
        } else if (id == 4) W2D_CALL(w2d_l10_options)(L10_DS(0x288b));
        else if (id == 5) {
            W2D_CALL(w2d_l10_send)(65, 0, 0);
            W2D_CALL(w2d_l10_cursor)(14);
            *busy = 1;
        } else if (id >= 6 && id <= 13) {
            uint8_t *text = (uint8_t *)(rename + 1);
            *rename = (int16_t)(id - 6);
            W2D_CALL(w2d_l10_copyName)(text, names + 20 * *rename);
            if (W2D_CALL(w2d_l10_edit)(L10_DS(0x2896), L10_DS(0x28a0), L10_DS(0x28b9), text, 1, 19, 160))
                W2D_CALL(w2d_l10_sendName)(69, (uint8_t *)rename, 22);
        } else if (id >= 14 && id <= 29) {
            message[0] = (int16_t)(id < 22 ? id - 14 : id - 22);
            message[1] = id < 22;
            W2D_CALL(w2d_l10_sendName)(70, (uint8_t *)message, 4);
        } else if (id >= 30 && id <= 37) {
            message[0] = (int16_t)(id - 30);
            *value = next_level(message[0], *network, control, mode, present, owners);
            message[1] = *value;
            W2D_CALL(w2d_l10_sendName)(68, (uint8_t *)message, 4);
        } else if (id == 38 || id == 39) {
            *value = id == 38;
            W2D_CALL(w2d_l10_sendName)(71, (uint8_t *)value, 2);
        } else if (id == 40 || id == 41) {
            *mail = id == 40;
            W2D_CALL(w2d_l10_redraw)();
        }
        break;
    }
    if (!W2D_CALL(w2d_l10_playing)()) W2D_CALL(w2d_l10_music)(0);
    return 0;
}
