#include "dlane24_stack.h"

/* The combat bonuses the stack dialog of Deluxe 2.2.4 shows (segment aeed).

   record is an army type's data (62 bytes): four strength bonuses of its own by terrain class, four for the whole
   group, then its effects. leadership is ds:0x1b3e, the group bonus of a hero by strength. */

enum {
    OWN_BONUS = 0x20, GROUP_BONUS = 0x28, EFFECT_WALLS = 0x30, EFFECT_OTHER = 0x32, EFFECT_KIND = 0x34, TERRAINS = 4,
    OPEN = 0, HILLS = 1, WOODS = 2, MOUNTAINS = 3
};
enum { STRENGTH_MAX = 9, SHIP_STRENGTH = 4, KIND_GROUP = 4, TEXTS = 0xa4 };
enum {
    TEXT_SHIP = 1, TEXT_HERO, TEXT_KIND2, TEXT_KIND3, TEXT_WALLS, TEXT_KIND1, TEXT_OTHER, TEXT_GROUP = 8, TEXT_OWN = 0xc,
    TEXT_EVERYWHERE = 0x10, TEXT_KIND4 = 0x11
};

static int16_t hero_strength(const uint8_t *army)
{
    const int16_t strength = (int16_t)((int8_t)army[L24_ARMY_STRENGTH] + W2D_CALL(w2d_l24_itemStrength)(army));
    return strength > STRENGTH_MAX ? STRENGTH_MAX : strength;
}

static int16_t hero_command(const uint8_t *army, const int16_t *leadership)
{
    const int16_t bonus = leadership[hero_strength(army)];
    return (int16_t)(bonus + W2D_CALL(w2d_l24_itemCommand)(army));
}

static uint32_t text_of(const int16_t *strings, int16_t line)
{
    return W2D_CALL(w2d_l24_stringText)(*strings, TEXTS, line);
}

/* 2.2.4 aeed:1fd0: an army's special abilities as one line: the first that applies. army 0 asks for the type
   itself. The four strength bonuses are tried from the mountains down, the group's before its own. */
uint32_t w2d_formatArmyCombatBonusLine(int16_t type, uint32_t army, const int16_t *strings, const int16_t *leadership,
    const uint8_t *game, const uint8_t *armies, uint8_t *line, uint8_t *record, uint8_t *terrain)
{
    const uint8_t *data = l24_army(armies, army);
    int16_t text = 0, value = 0;
    line[0] = 0;
    if (army && (l24_rd16(data, L24_ARMY_FLAGS) & L24_FLAG_SHIP)) {
        const int16_t strength = (int8_t)data[L24_ARMY_STRENGTH];
        W2D_CALL(w2d_l24_format)(line, text_of(strings, TEXT_SHIP), strength < SHIP_STRENGTH ? strength : SHIP_STRENGTH);
        return L24_DATA(0x99ee);
    }
    if (type != L24_TYPE_HERO)
        W2D_CALL(w2d_l24_typeRecord)(type, record);
    const int16_t kind = l24_rd16(record, EFFECT_KIND);
    const int16_t *const group = (const int16_t *)(const void *)(record + GROUP_BONUS);
    if (type == L24_TYPE_HERO && army) {
        const int16_t command = hero_command(data, leadership), limit = l24_rd16(game, L24_LIMIT);
        text = TEXT_HERO;
        value = limit < command ? limit : command;
    } else if (kind == 2 || kind == 3) {
        W2D_CALL(w2d_l24_copyText)(line, text_of(strings, kind == 2 ? TEXT_KIND2 : TEXT_KIND3));
    } else if (l24_rd16(record, EFFECT_WALLS)) {
        text = TEXT_WALLS;
        value = group[HILLS];
    } else if (group[MOUNTAINS] && group[WOODS] && group[HILLS] && group[OPEN]) {
        text = TEXT_EVERYWHERE;
        value = group[OPEN];
    } else if (kind == 1 || kind == KIND_GROUP) {
        W2D_CALL(w2d_l24_copyText)(line, text_of(strings, kind == 1 ? TEXT_KIND1 : TEXT_KIND4));
    } else if (l24_rd16(record, EFFECT_OTHER)) {
        text = TEXT_OTHER;
        value = l24_rd16(record, EFFECT_OTHER);
    } else {
        for (int16_t i = 0; i < 2 * TERRAINS; ++i) {
            const int16_t place = (int16_t)(MOUNTAINS - i % TERRAINS);
            value = l24_rd16(record, (i < TERRAINS ? GROUP_BONUS : OWN_BONUS) + 2 * place);
            if (value == 0)
                continue;
            text = (int16_t)(TEXT_GROUP + i);
            if (place < WOODS)
                break;
            W2D_CALL(w2d_l24_terrainName)(place == MOUNTAINS ? 5 : 4, terrain, 0);
            W2D_CALL(w2d_l24_formatName)(line, text_of(strings, text), value, terrain);
            return L24_DATA(0x99ee);
        }
    }
    if (text)
        W2D_CALL(w2d_l24_format)(line, text_of(strings, text), value);
    return L24_DATA(0x99ee);
}

/* 2.2.4 aeed:23ba: the strength in battle of each marked army: its own with its bonus for the terrain (9 at most)
   and the group's bonus, which is the heroes' command and the best army's, up to the game's limit. */
void w2d_collectStackBonusBreakdown(uint8_t *bonus, const uint32_t *selected, const uint8_t *stack,
    const int16_t *count, const int16_t *leadership, const uint8_t *game, const uint8_t *armies, uint8_t *record)
{
    const uint8_t *leader = l24_army(armies, *selected);
    const int16_t terrain = W2D_CALL(w2d_l24_battleTerrain)(l24_rd16(leader, 0), l24_rd16(leader, 2));
    const uint8_t rough = terrain >= 0 && terrain < TERRAINS;
    int16_t command = 0, extra = 0;
    uint8_t best = 0;
    for (int16_t i = 0; i < *count; ++i) {
        const uint8_t *army = l24_place(armies, stack, i);
        if (stack[L24_MARK + i] == 0 || (l24_rd16(army, L24_ARMY_FLAGS) & L24_FLAG_SHIP))
            continue;
        if ((int8_t)army[L24_ARMY_TYPE] == L24_TYPE_HERO) {
            command = (int16_t)(command + hero_command(army, leadership));
            continue;
        }
        W2D_CALL(w2d_l24_typeRecord)((int8_t)army[L24_ARMY_TYPE], record);
        const int16_t group = rough ? l24_rd16(record, GROUP_BONUS + 2 * terrain) : 0;
        if (group && best < group) {
            command = (int16_t)(command + group - best);
            best = (uint8_t)group;
        } else if (l24_rd16(record, EFFECT_KIND) == KIND_GROUP) {
            extra = 1;
        }
    }
    command = (int16_t)(command + extra);
    if (l24_rd16(game, L24_LIMIT) < command)
        command = l24_rd16(game, L24_LIMIT);
    for (int16_t i = 0; i < *count; ++i) {
        const uint8_t *army = l24_place(armies, stack, i);
        const int16_t type = (int8_t)army[L24_ARMY_TYPE];
        int16_t strength = (int8_t)army[L24_ARMY_STRENGTH];
        if (stack[L24_MARK + i] == 0)
            continue;
        if (type != L24_TYPE_HERO)
            W2D_CALL(w2d_l24_typeRecord)(type, record);
        if (l24_rd16(army, L24_ARMY_FLAGS) & L24_FLAG_SHIP)
            strength = SHIP_STRENGTH;
        else if (type == L24_TYPE_HERO)
            strength = (int16_t)(strength + W2D_CALL(w2d_l24_itemStrength)(army));
        else if (rough)
            strength = (int16_t)(strength + l24_rd16(record, OWN_BONUS + 2 * terrain));
        l24_wr16(bonus, 2 * i, (int16_t)((strength < STRENGTH_MAX ? strength : STRENGTH_MAX) + command));
    }
}
