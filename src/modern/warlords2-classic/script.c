#include "script.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* BIOS scan codes of the letters, for Alt keys (0x100 | scan). */
static const unsigned char scan[26] = {0x1e, 0x30, 0x2e, 0x20, 0x12, 0x21, 0x22, 0x23, 0x17,
                                       0x24, 0x25, 0x26, 0x32, 0x31, 0x18, 0x19, 0x10, 0x13,
                                       0x1f, 0x14, 0x16, 0x2f, 0x11, 0x2d, 0x15, 0x2c};

static int key_code(const char *name)
{
    static const struct { const char *name; int key; } named[] = {
        {"esc", 27}, {"enter", 13}, {"space", ' '}, {"tab", 9}, {"up", W2_KEY_UP},
        {"down", W2_KEY_DOWN}, {"left", W2_KEY_LEFT}, {"right", W2_KEY_RIGHT},
        {"f1", W2_KEY_F1}, {"ins", W2_KEY_INSERT}};
    for (size_t i = 0; i < sizeof(named) / sizeof(named[0]); ++i)
        if (!strcmp(name, named[i].name)) return named[i].key;
    if (!strncmp(name, "alt+", 4) && isalpha((unsigned char)name[4]) && !name[5])
        return 0x100 | scan[tolower((unsigned char)name[4]) - 'a'];
    if (!strncmp(name, "ctrl+", 5) && isalpha((unsigned char)name[5]) && !name[6])
        return tolower((unsigned char)name[5]) - 'a' + 1;
    if (name[0] && !name[1]) return (unsigned char)name[0];
    return -1;
}

static void queue(W2Screen *screen, W2EventType type, int key, int x, int y, double at)
{
    W2Event e = {type, key, x, y};
    w2_screenQueueEvent(screen, &e, at);
}

static int step(W2cScript *s, W2Screen *screen, double at, const char *command)
{
    char verb[16], arg[32] = "";
    int x = 0, y = 0;
    int n = sscanf(command, "%15s %31s %d", verb, arg, &y);
    if (n < 1) return 0;
    if (!strcmp(verb, "key")) {
        int k = n >= 2 ? key_code(arg) : -1;
        if (k < 0) return 0;
        queue(screen, W2_EVENT_KEY, k, 0, 0, at);
        return 1;
    }
    if (!strcmp(verb, "shot")) {
        if (n < 2 || s->count >= W2C_SCRIPT_SHOTS) return 0;
        s->at[s->count] = at;
        snprintf(s->name[s->count++], sizeof(s->name[0]), "%s", arg);
        return 1;
    }
    if (n < 3) return 0;
    x = atoi(arg);
    static const struct { const char *verb; W2EventType type; } mouse[] = {
        {"down", W2_EVENT_LEFT_DOWN}, {"up", W2_EVENT_LEFT_UP}, {"rdown", W2_EVENT_RIGHT_DOWN},
        {"rup", W2_EVENT_RIGHT_UP}, {"move", W2_EVENT_MOVE}};
    if (!strcmp(verb, "click")) {
        queue(screen, W2_EVENT_MOVE, 0, x, y, at);
        queue(screen, W2_EVENT_LEFT_DOWN, 0, x, y, at);
        queue(screen, W2_EVENT_LEFT_UP, 0, x, y, at + 50);
        return 1;
    }
    for (size_t i = 0; i < sizeof(mouse) / sizeof(mouse[0]); ++i)
        if (!strcmp(verb, mouse[i].verb)) {
            queue(screen, mouse[i].type, 0, x, y, at);
            return 1;
        }
    return 0;
}

/* @FILE: the file's lines are the steps; a line starting with # is a note. */
static char *read_steps(const char *path)
{
    FILE *f = fopen(path, "rb");
    if (!f) {
        fprintf(stderr, "Cannot read the input script %s\n", path);
        return NULL;
    }
    static char text[16384];
    size_t n = fread(text, 1, sizeof(text) - 1, f);
    fclose(f);
    text[n] = 0;
    for (char *line = text; *line;) {
        char *end = line + strcspn(line, "\r\n");
        if (*line == '#') memset(line, ' ', (size_t)(end - line));
        if (!*end) break;
        *end = ';';
        line = end + 1;
    }
    return text;
}

int w2c_scriptLoad(W2cScript *s, W2Screen *screen, const char *text, const char *folder)
{
    memset(s, 0, sizeof(*s));
    s->folder = folder;
    if (text && *text == '@') {
        text = read_steps(text + 1);
        if (!text) return 0;
    }
    while (text && *text) {
        const char *end = strchr(text, ';');
        size_t len = end ? (size_t)(end - text) : strlen(text);
        char item[128];
        if (len >= sizeof(item)) return 0;
        memcpy(item, text, len);
        item[len] = 0;
        if (strspn(item, " \t") == len) {
            text = end ? end + 1 : text + len;
            continue;
        }
        char *colon = strchr(item, ':');
        if (!colon) return 0;
        *colon = 0;
        double at = atof(item);
        if (!step(s, screen, at, colon + 1)) {
            fprintf(stderr, "Bad input step: %s:%s\n", item, colon + 1);
            return 0;
        }
        if (at > s->last_ms) s->last_ms = at;
        text = end ? end + 1 : text + len;
    }
    return 1;
}

void w2c_scriptTick(void *context, W2cUi *ui)
{
    W2cScript *s = context;
    double now = w2_screenMillis(ui->screen);
    for (int i = 0; i < s->count; ++i) {
        if (s->taken[i] || now < s->at[i]) continue;
        s->taken[i] = 1;
        if (!s->folder) continue;
        char path[600];
        snprintf(path, sizeof(path), "%s/%s.bmp", s->folder, s->name[i]);
        if (w2_screenSaveBitmap(ui->screen, path)) printf("shot %s at %.1f ms\n", s->name[i], now);
        else fprintf(stderr, "Cannot write %s\n", path);
    }
}
