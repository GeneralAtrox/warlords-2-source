#include "pilot_aa5.h"
#include "string.h"
#include "image_bridge.h"

/* The owner byte of city `index` of the block with its count word; -1 reads the byte just before the first
   record, which is relations byte +0x16 (3c04:0x1551). */
static int16_t ownerOf(const uint8_t *cities, const uint8_t *relations, int16_t index)
{
    return index == -1 ? (int16_t)(int8_t)relations[0x16] : AA5_OWNER(cities, index);
}

static int16_t absolute(int16_t v)
{
    return (int16_t)(v < 0 ? (uint16_t)(0 - (uint16_t)v) : (uint16_t)v);
}

static int16_t addWord(int16_t score, uint16_t value)
{
    return (int16_t)((uint16_t)score + value);
}

/* 1.02 5f19:0e04 with its tail at 5f19:147f (ai_pick_enemy): the opponent the current side's next assault plan
   goes after, or -1. Each side starts with a 1d10 roll (from the last side down); owned and unflagged-city
   counts per owner come from the cities, the side's own cities give the affiliation counts, the AI's plans
   (count word +0x24a, records of 0x5c bytes from +0x24c, opponent word +0x24e) count the opponents already
   chosen, an enemy holding the side's capital city gets +20, and a side whose capital (record x, y at +0xe,
   +0x10 of the 0x14-byte side records, found with city_at) the current side holds gets +15. The score adds the
   roll, the AI block's six tables of eight words at +0x3bc (x4), +0x3cc, +0x3dc, +0x3ec (x2), +0x3fc (x2),
   +0x40c (x2), the side's preference word (+0x18 for a human side, else +0x1c/+0x1a/+0x1e by the personality
   word), |difference of the diplomacy words (3c04:0x10e3)| / 8 and |difference of the owned counts| / 4. Then
   the human-advantage rules, the avoid-human check (558d:0a6e, the original), a side not at war when another
   is declared against, no unflagged cities with no plan active, the opening turns (before turn 8, or 4 with
   3c04:0x128 set) with nothing in tables +0x3dc and +0x3fc, and the rival count against the plans on it, each
   zero the score. The highest side with cities wins (never the current side); an occupier of the own capital
   takes it unless a plan-count entry equals it; a side without unflagged cities gives -1. */
int16_t w2c_pickAssaultOpponentBlock(W2cRandom *r, const uint8_t *side, const uint8_t *sideTypes,
                                     const uint8_t *personality, const uint8_t *flag116, const uint8_t *flag11c,
                                     const uint8_t *flag128, const uint8_t *present, const uint8_t *sides,
                                     const uint8_t *dipScore, const uint8_t *relations, const uint8_t *cities,
                                     const uint8_t *ai, const uint8_t *allowed, const uint8_t *turn)
{
    int me = aa5Word(side, 0) & 7;
    W2cAiImage *g = w2c_bridgeAssaultPlayerIn(me, ai, 0x420);
    W2cTurn *t = &g->b->turn;
    w2c_bridgeAiCitiesIn(g, cities, 8);
    w2c_bridgeWordsIn(t->levels, sideTypes, 8);
    w2c_bridgeWordsIn(g->ai.personality, personality, 8);
    g->nw.human_advantage = (int16_t)aa5Word(flag116, 0);
    g->nw.diplomacy_enabled = (int16_t)aa5Word(flag11c, 0);
    g->ai.distribute_cities = (int16_t)aa5Word(flag128, 0);
    w2c_bridgeWordsIn(t->active, present, 8);
    w2c_bridgeSidesIn(g->b, sides);
    w2c_bridgeWordsIn(t->diplomacy_score, dipScore, 8);
    memcpy(g->b->diplomacy, relations, 64);
    w2c_bridgeWordsIn(g->ai.side_policy, allowed, 8);
    t->round = aa5Word(turn, 0);
    g->ai.random = r;
    return (int16_t)w2c_pickAssaultOpponent(t);
}
