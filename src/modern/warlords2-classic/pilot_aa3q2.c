#include "pilot_aa3q.h"

static uint16_t word16(const uint8_t *block, uint16_t at)
{
    return (uint16_t)(block[at] | block[(uint16_t)(at + 1)] << 8);
}

static void set_word(uint8_t *block, uint16_t at, uint16_t value)
{
    block[at] = (uint8_t)value;
    block[(uint16_t)(at + 1)] = (uint8_t)(value >> 8);
}

/* Battle block from ds:0x41fb: +0 defending side (byte), +0x31 defender alive flags, +0x59 defender army types,
   +0xc9 attacker count, +0xca defender count (bytes), +0xcb attacker and +0xeb defender far pointers (4 bytes
   each) to army records (Ghidra segment 2e1d, offset 0x8880 + index * 0x16). */
/* The army table's segment as the checker loads the program (Ghidra 2e1d, one 0x1000 lower). */
#define ARMY_SEGMENT 0x1e1d
#define B_SIDE 0x00
#define B_ALIVE 0x31
#define B_TYPE 0x59
#define B_ATTACKERS 0xc9
#define B_DEFENDERS 0xca
#define B_ATTACKER_PTR 0xcb
#define B_DEFENDER_PTR 0xeb

static int points_at_army(const uint8_t *battle, uint16_t at, int16_t army)
{
    return word16(battle, (uint16_t)(at + 2)) == ARMY_SEGMENT && word16(battle, at) == (uint16_t)(0x8880 + army * 0x16);
}

static int hero_attacked(const uint8_t *battle, int16_t hero)
{
    for (int16_t i = 0; i < (int16_t)(int8_t)battle[B_ATTACKERS]; ++i)
        if (points_at_army(battle, (uint16_t)(B_ATTACKER_PTR + i * 4), hero))
            return 1;
    return 0;
}

static int city_intact(const uint8_t *cities, const uint8_t *tiles, const uint8_t *classes, int16_t city)
{
    const uint8_t *c = cities + (uint16_t)(city * 0x41);
    return classes[tiles[(uint16_t)(word16(c, 2) * 0xe0 + word16(c, 0) * 2)]] == 10;
}

/* The quest fails: for a human turn the message pair `code` (get_string 0 and 1) is shown, and the quest ends. */
static int16_t fail(int16_t code, uint8_t *quests, uint16_t q)
{
    set_word(quests, q, 0);
    if (W2C_CALL(w2c_isComputerTurnBlocksaa3q)() == 0) {
        uint32_t second = W2C_CALL(w2c_getStringBlocksaa3q)(code, 1);
        uint32_t first = W2C_CALL(w2c_getStringBlocksaa3q)(code, 0);
        W2C_CALL(w2c_questMessageBlocksaa3q)((int32_t)first, (int32_t)second);
    }
    return 0;
}

/* 1.02 4976:1ded (quest_check): checks the current side's quest (record 3c04:0x1103 + side * 0xc: +0 active, +2
   type, +4 hero, +6 target, +8 goal, +0xa progress) after `event`. Returns 1 when the quest was completed. With no
   quest it returns 0; when the hero's army no longer belongs to the side the quest fails (message 0x20). Events
   (jump table cs:0x2745 on event + 1): -1 validate (a razed occupy/raze city 0x21, a city already ours 0x2a, a
   hero target no longer a hero 0x29, an armies target side gone 0x27, an item target gone 0x28); 0 battle won (the
   hero among the attackers: armies quest counts dead defenders of the target side, unit quest a dead defender of
   the target type, hero quest the target hero among the dead); 4 city occupied (occupy done when the hero fought,
   else fails 0x22; a raze target taken intact fails 0x23); 1 city pillaged for `value` gold (a city quest target
   taken intact fails 0x24; a gold quest with the hero fighting adds `value`); 2 city razed (a raze target razed
   at the hero's square, owner 15, completes when the hero fought, else fails 0x25; an occupy target razed fails
   0x26); 3 item taken (the hero picks up the target item, which leaves the map). On completion the quest ends, the
   long `extra` is kept at ds:0x3f64, quest_choose_reward (4976:1909) and quest_give_reward (4976:1c02) run, and a
   human turn hears cue 3 and sees the reward (4976:1520). */
int16_t w2c_checkQuestBlock(int16_t event, int16_t unused, int16_t value, int32_t extra, const uint8_t *side,
                            uint8_t *quests, const uint8_t *armies, const uint8_t *cities, const uint8_t *tiles,
                            const uint8_t *classes, const uint8_t *active, uint8_t *items, const uint8_t *battle,
                            uint8_t *rewardNote)
{
    (void)unused;
    int16_t current = (int16_t)word16(side, 0);
    uint16_t q = (uint16_t)(current * 0xc);
    if (word16(quests, q) == 0)
        return 0;
    int16_t type = (int16_t)word16(quests, (uint16_t)(q + 2));
    int16_t hero = (int16_t)word16(quests, (uint16_t)(q + 4));
    int16_t target = (int16_t)word16(quests, (uint16_t)(q + 6));
    if ((int16_t)(int8_t)armies[(uint16_t)(hero * 0x16 + 5)] != current)
        return fail(0x20, quests, q);
    const uint8_t *city = cities + (uint16_t)(target * 0x41);
    int ours = (int16_t)(int8_t)city[0x15] == current;
    int done = 0;
    switch ((uint16_t)(event + 1)) {
    case 0:
        if (type == 4 && !city_intact(cities, tiles, classes, target))
            return fail(0x21, quests, q);
        if (type == 5 && !city_intact(cities, tiles, classes, target))
            return fail(0x21, quests, q);
        if ((type == 5 || type == 4) && ours)
            return fail(0x2a, quests, q);
        if (type == 0 && armies[(uint16_t)(target * 0x16 + 4)] != 0x1c)
            return fail(0x29, quests, q);
        if (type == 3 && word16(active, (uint16_t)(target * 2)) == 0)
            return fail(0x27, quests, q);
        if (type == 1 && items[(uint16_t)(target * 0x1d)] == 0)
            return fail(0x28, quests, q);
        break;
    case 1:
        if (!hero_attacked(battle, hero))
            break;
        if (type == 3 && (int16_t)(int8_t)battle[B_SIDE] == target) {
            uint16_t dead = 0;
            for (int16_t i = 0; i < (int16_t)(int8_t)battle[B_DEFENDERS]; ++i)
                if (battle[B_ALIVE + i] == 0)
                    ++dead;
            set_word(quests, (uint16_t)(q + 10), (uint16_t)(word16(quests, (uint16_t)(q + 10)) + dead));
            done = (int16_t)word16(quests, (uint16_t)(q + 10)) >= (int16_t)word16(quests, (uint16_t)(q + 8));
        } else if (type == 2) {
            for (int16_t i = 0; i < (int16_t)(int8_t)battle[B_DEFENDERS] && !done; ++i)
                done = battle[B_ALIVE + i] == 0 && (int16_t)(int8_t)battle[B_TYPE + i] == target;
        } else if (type == 0) {
            for (int16_t i = 0; i < (int16_t)(int8_t)battle[B_DEFENDERS] && !done; ++i)
                done = battle[B_ALIVE + i] == 0 && points_at_army(battle, (uint16_t)(B_DEFENDER_PTR + i * 4), target);
        }
        break;
    case 5: {
        int fought = hero_attacked(battle, hero);
        if (type == 4 && ours && city_intact(cities, tiles, classes, target)) {
            if (!fought)
                return fail(0x22, quests, q);
            done = 1;
        }
        if (type == 5 && ours && city_intact(cities, tiles, classes, target))
            return fail(0x23, quests, q);
        break;
    }
    case 2: {
        int fought = hero_attacked(battle, hero);
        if ((type == 5 || type == 4) && ours && city_intact(cities, tiles, classes, target))
            return fail(0x24, quests, q);
        if (fought && type == 6) {
            set_word(quests, (uint16_t)(q + 10), (uint16_t)(word16(quests, (uint16_t)(q + 10)) + (uint16_t)value));
            done = (int16_t)word16(quests, (uint16_t)(q + 10)) >= (int16_t)word16(quests, (uint16_t)(q + 8));
        }
        break;
    }
    case 3: {
        int fought = hero_attacked(battle, hero);
        const uint8_t *h = armies + (uint16_t)(hero * 0x16);
        if (type == 5 && city[0x15] == 0xf && !city_intact(cities, tiles, classes, target) &&
            W2C_CALL(w2c_cityAtBlocksaa3q)((int16_t)word16(h, 0), (int16_t)word16(h, 2)) == target) {
            if (!fought)
                return fail(0x25, quests, q);
            done = 1;
        }
        if (type == 4 && !city_intact(cities, tiles, classes, target))
            return fail(0x26, quests, q);
        break;
    }
    case 4:
        if (type == 1 && items[(uint16_t)(target * 0x1d)] == 3 &&
            (int16_t)word16(items, (uint16_t)(target * 0x1d + 1)) == hero) {
            items[(uint16_t)(target * 0x1d)] = 0;
            done = 1;
        }
        break;
    default:
        break;
    }
    if (!done)
        return 0;
    set_word(quests, q, 0);
    set_word(rewardNote, 0, (uint16_t)extra);
    set_word(rewardNote, 2, (uint16_t)((uint32_t)extra >> 16));
    int16_t amount = 0;
    int16_t reward = W2C_CALL(w2c_chooseQuestRewardBlocksaa3q)(&amount);
    W2C_CALL(w2c_giveQuestRewardBlocksaa3q)(reward, amount);
    if (W2C_CALL(w2c_isComputerTurnBlocksaa3q)() == 0) {
        W2C_CALL(w2c_musicCueBlocksaa3q)(3);
        W2C_CALL(w2c_questRewardDialogBlocksaa3q)(reward, amount);
    }
    return 1;
}

/* 1.02 4976:0000 (auto_ui_temple): the temple dialog. Cue 5, the site under the selected stack (far pointer
   ds:0x5e62, site_at 828e:04b5) names the temple in string 0x13/0 (sprintf into the 80-byte local), three lines are
   drawn (7ecb:00d6), the menu flag ds:0x166a is set, item 0x148 is enabled and item 0x149 (request a quest) is
   enabled (1) only when word 3c04:0x11e is set, the side has no active quest and a hero is selected (far pointer
   ds:0x5e5e not null), else greyed (2). `sites` starts one record early (3c04:0x7f2) so site -1 has a name too. */
void w2c_canRequestTempleQuestBlock(const uint8_t *side, const uint8_t *quests, const uint8_t *enabled,
                                    const uint8_t *heroCell, const uint8_t *stack, const uint8_t *sites,
                                    uint8_t *buffer, uint8_t *menuFlag)
{
    W2C_CALL(w2c_musicCueBlocksaa3q)(5);
    int16_t site = W2C_CALL(w2c_siteAtBlocksaa3q)((int16_t)word16(stack, 0), (int16_t)word16(stack, 2));
    W2C_CALL(w2c_dialogSaveBlocksaa3q)();
    W2C_CALL(w2c_dialogScreenBlocksaa3q)(9);
    W2C_CALL(w2c_dialogFrameBlocksaa3q)(2, 7, 6, 1);
    uint32_t format = W2C_CALL(w2c_getStringBlocksaa3q)(0x13, 0);
    W2C_CALL(w2c_sprintfBlocksaa3q)(buffer, (int32_t)format, sites + (int16_t)((site + 1) * 0x1f + 4));
    W2C_CALL(w2c_drawTextBlocksaa3q)(0x140, 0x10e, buffer);
    W2C_CALL(w2c_drawStringBlocksaa3q)(0x140, 0x122, (int32_t)W2C_CALL(w2c_getStringBlocksaa3q)(0x13, 1));
    W2C_CALL(w2c_drawStringBlocksaa3q)(0x140, 0x136, (int32_t)W2C_CALL(w2c_getStringBlocksaa3q)(0x13, 2));
    W2C_CALL(w2c_dialogFinishBlocksaa3q)(0xf);
    set_word(menuFlag, 0, 1);
    W2C_CALL(w2c_menuItemBlocksaa3q)(0x148, 1);
    int16_t current = (int16_t)word16(side, 0);
    int request = word16(enabled, 0) != 0 && word16(quests, (uint16_t)(current * 0xc)) == 0 &&
                  (word16(heroCell, 0) != 0 || word16(heroCell, 2) != 0);
    W2C_CALL(w2c_menuItemBlocksaa3q)(0x149, request ? 1 : 2);
    W2C_CALL(w2c_dialogRestoreBlocksaa3q)();
}
