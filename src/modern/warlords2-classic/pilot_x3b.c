#include "pilot_x3.h"

#include "pilot_t.h"

static uint16_t word16(const uint8_t *block, uint16_t at)
{
    return (uint16_t)(block[at] | block[(uint16_t)(at + 1)] << 8);
}

static void put16(uint8_t *block, uint16_t at, uint16_t value)
{
    block[at] = (uint8_t)value;
    block[(uint16_t)(at + 1)] = (uint8_t)(value >> 8);
}

/* Byte `at` of the city's 65-byte record (block ds 3c04:0x157d), as a signed value the way the original's cbw reads
   it. Offsets: +0x15 owner, +0x16 army type of slot 0..3, +0x1e its strength, +0x22 its movement. */
static int16_t cityByte(const uint8_t *cities, uint16_t city, uint16_t at)
{
    return (int16_t)(int8_t)cities[(uint16_t)(city * 0x41 + at)];
}

/* A city of the current side that is not already an assault's rally city and is a supplier (5f19:0a7a, an original
   callee until rebuilt): owner matches, then the callee says yes. */
static int canSupply(const uint8_t *cities, uint16_t current, uint16_t city)
{
    if (cityByte(cities, city, 0x15) != (int16_t)current)
        return 0;
    return W2C_CALL(w2c_canSupplyPlanBlocks)((int16_t)city, 1) != 0;
}

/* Shared by three passes: how many of the `reserve` count the flags may keep. A count above 3 keeps all but 4
   of them marked; up to 3 keeps none marked free. */
static uint16_t reserveOf(int16_t count)
{
    return (uint16_t)(count > 3 ? count - 4 : count);
}

/* 1.02 59bf:01b3 (ai_evaluate_city_production): reviews the current side's cities (word 3c04:0x110, the city count word
   3c04:0x157b, records at 3c04:0x157d) as suppliers for assault plans and rewrites the AI block (far pointer ds:0x40ee):
   - Counts the active plans (word +0x24c of each 0x5c-byte record from +0x24c, the count in word +0x24a), clears
     the words +0x3a..+0x40, and keeps up to eight best strengths of the side's cities whose AI flag byte
     (+0x11e + city) is cut to 0x37 and whose status (+0x56 + city) is not 7 and that have a slot for a plan
     (623c:1a4d, an original callee): a slot's strength (byte +0x1e) plus 2 when its army type's trait byte +5
     (table ds:0x45c4, 6 bytes a type) is 1. The word +0x3a is the smallest of them, at most 4.
   - With 4 active plans, marks flag 0x40 on suppliers whose flag 2 is set and that have a slot of a type with
     trait byte +0 and strength above 4, counted into word +0x3c (flyers).
   - With 3 or more, suppliers with flag 0x40 give up the mark once the count above 3 (reserve) is used; the
     others with a slot of movement 16 or more that is strong enough or has trait +5 set get flag 0x80, counted
     in +0x3e (fast).
   - With 2 or more, the same for flag 8 and movement 12 (the fast count above 7 relaxes the movement to 16),
     counted in +0x40 (mobile); mobile slots are counted for the plan flags.
   - Finally flag 8 is removed from unmarked suppliers beyond the mobile reserve, and each active plan gets a
     minimum move (+0x2a4: 8) and, by its number, policy flags (+0x2a6 bits 0x10, 8, 0x20) and a move of 12, 16 or 12. */
void w2c_reviewAssaultSuppliersBlock(const uint8_t *side, const uint8_t *cityCount, const uint8_t *cities,
                                     const uint8_t *traits, uint8_t *ai)
{
    uint16_t current = word16(side, 0);
    uint16_t active = 0;
    int16_t strengths[8];
    int16_t previous = 0;
    int16_t slot = 0;
    uint16_t city;

    for (uint16_t n = word16(ai, 0x24a); n != 0;) {
        n--;
        if (word16(ai, (uint16_t)(n * 0x5c + 0x24c)) != 0)
            active++;
    }
    put16(ai, 0x40, 0);
    put16(ai, 0x3e, 0);
    put16(ai, 0x3c, 0);
    put16(ai, 0x3a, 0);
    for (int i = 0; i < 8; i++)
        strengths[i] = 0;

    for (city = word16(cityCount, 0); city != 0;) {
        city--;
        if (cityByte(cities, city, 0x15) != (int16_t)current)
            continue;
        ai[(uint16_t)(0x11e + city)] &= 0x37;
        if (ai[(uint16_t)(0x56 + city)] == 7)
            continue;
        if (W2C_CALL(w2c_armySlotForPlanBlocks)((int16_t)city, &slot) == 0)
            continue;
        int16_t lowest = previous;
        int16_t replace = -1;
        int16_t value = cityByte(cities, city, (uint16_t)(slot + 0x1e));
        if (traits[(uint16_t)(cityByte(cities, city, (uint16_t)(slot + 0x16)) * 6 + 5)] == 1)
            value = (int16_t)(value + 2);
        for (int i = 7; i >= 0; i--) {
            if (strengths[i] == 0) {
                strengths[i] = value;
                replace = -1;
                break;
            }
            if (strengths[i] < lowest) {
                lowest = strengths[i];
                replace = (int16_t)i;
            }
        }
        if (replace != -1)
            strengths[replace] = value;
        previous = value;
    }
    int16_t threshold = 100;
    for (int i = 7; i >= 0; i--) {
        if (strengths[i] != 0 && strengths[i] < threshold)
            threshold = strengths[i];
    }
    put16(ai, 0x3a, (uint16_t)(threshold <= 4 ? threshold : 4));

    if (active == 4) {
        for (city = word16(cityCount, 0); city != 0;) {
            city--;
            if (!canSupply(cities, current, city) || (ai[(uint16_t)(0x11e + city)] & 2) == 0)
                continue;
            int found = 0;
            for (int k = 3; k >= 0; k--) {
                int16_t unit = cityByte(cities, city, (uint16_t)(0x16 + k));
                if (unit < 0 || traits[(uint16_t)(unit * 6)] == 0)
                    continue;
                if ((int8_t)cities[(uint16_t)(city * 0x41 + 0x1e + k)] > 4)
                    found = 1;
            }
            if (found) {
                put16(ai, 0x3c, (uint16_t)(word16(ai, 0x3c) + 1));
                ai[(uint16_t)(0x11e + city)] |= 0x40;
            }
        }
    }
    int16_t flyers = (int16_t)word16(ai, 0x3c);
    int flyersKept = flyers > 3;
    uint16_t reserve = reserveOf(flyers);
    if ((int16_t)active >= 3) {
        for (city = word16(cityCount, 0); city != 0;) {
            city--;
            if (!canSupply(cities, current, city))
                continue;
            if ((ai[(uint16_t)(0x11e + city)] & 0x40) != 0) {
                if (reserve == 0)
                    continue;
                ai[(uint16_t)(0x11e + city)] &= 0xbf;
                reserve--;
            }
            int found = 0;
            for (int k = 3; k >= 0; k--) {
                int16_t unit = cityByte(cities, city, (uint16_t)(0x16 + k));
                if (unit < 0)
                    continue;
                if (traits[(uint16_t)(unit * 6 + 5)] != 1 &&
                    cityByte(cities, city, (uint16_t)(0x1e + k)) < (int16_t)word16(ai, 0x3a))
                    continue;
                if ((int8_t)cities[(uint16_t)(city * 0x41 + 0x22 + k)] >= 0x10)
                    found = 1;
            }
            if (found) {
                put16(ai, 0x3e, (uint16_t)(word16(ai, 0x3e) + 1));
                ai[(uint16_t)(0x11e + city)] |= 0x80;
            }
        }
    }
    int16_t fast = (int16_t)word16(ai, 0x3e);
    int fastOver7 = fast > 7;
    int fastKept = fast > 3;
    reserve = reserveOf(fast);
    uint16_t mobileSlots = 0;
    if ((int16_t)active >= 2) {
        for (city = word16(cityCount, 0); city != 0;) {
            city--;
            if (!canSupply(cities, current, city) || (ai[(uint16_t)(0x11e + city)] & 0x40) != 0)
                continue;
            if ((ai[(uint16_t)(0x11e + city)] & 0x80) != 0) {
                if (reserve == 0)
                    continue;
                ai[(uint16_t)(0x11e + city)] &= 0x7f;
                reserve--;
            }
            int found = 0;
            for (int k = 3; k >= 0; k--) {
                int16_t unit = cityByte(cities, city, (uint16_t)(0x16 + k));
                if (unit < 0)
                    continue;
                if (traits[(uint16_t)(unit * 6 + 5)] != 1 &&
                    cityByte(cities, city, (uint16_t)(0x1e + k)) < (int16_t)word16(ai, 0x3a))
                    continue;
                int8_t move = (int8_t)cities[(uint16_t)(city * 0x41 + 0x22 + k)];
                if (move < 0xc)
                    continue;
                mobileSlots++;
                if (!fastOver7 || move >= 0x10)
                    found = 1;
            }
            if (found) {
                put16(ai, 0x40, (uint16_t)(word16(ai, 0x40) + 1));
                ai[(uint16_t)(0x11e + city)] |= 8;
            }
        }
    }
    int mobileSlotsOver7 = (int16_t)mobileSlots > 7;
    int16_t mobile = (int16_t)word16(ai, 0x40);
    int mobileKept = mobile > 3;
    reserve = reserveOf(mobile);
    for (city = word16(cityCount, 0); city != 0;) {
        city--;
        if (cityByte(cities, city, 0x15) != (int16_t)current || (ai[(uint16_t)(0x11e + city)] & 0xc0) != 0 ||
            (ai[(uint16_t)(0x11e + city)] & 8) == 0 || reserve == 0)
            continue;
        ai[(uint16_t)(0x11e + city)] &= 0xf7;
        reserve--;
    }

    for (uint16_t n = word16(ai, 0x24a); n != 0;) {
        n--;
        uint16_t plan = (uint16_t)(n * 0x5c);
        if (word16(ai, (uint16_t)(plan + 0x24c)) == 0)
            continue;
        put16(ai, (uint16_t)(plan + 0x2a4), 8);
        if (n > 3)
            continue;
        uint16_t flags = word16(ai, (uint16_t)(plan + 0x2a6));
        switch (n) {
        case 0:
            put16(ai, (uint16_t)(plan + 0x2a4), mobileSlotsOver7 ? 0xc : 8);
            break;
        case 1:
            flags &= 0xffef;
            put16(ai, (uint16_t)(plan + 0x2a6), flags);
            if (mobileKept) {
                put16(ai, (uint16_t)(plan + 0x2a6), (uint16_t)(flags | 0x10));
                put16(ai, (uint16_t)(plan + 0x2a4), 0xc);
            }
            break;
        case 2:
            flags &= 0xfff7;
            put16(ai, (uint16_t)(plan + 0x2a6), flags);
            if (fastKept) {
                put16(ai, (uint16_t)(plan + 0x2a6), (uint16_t)(flags | 8));
                put16(ai, (uint16_t)(plan + 0x2a4), 0x10);
            }
            break;
        default:
            flags &= 0xffdf;
            put16(ai, (uint16_t)(plan + 0x2a6), flags);
            if (flyersKept) {
                put16(ai, (uint16_t)(plan + 0x2a6), (uint16_t)(flags | 0x20));
                put16(ai, (uint16_t)(plan + 0x2a4), 0xc);
            }
            break;
        }
    }
}

/* 1.02 5f19:0000 (ai_phase_start_assault): starts an assault plan for the current side when the AI block's first word
   (ai +0) is set. Suppliers are the side's cities (3c04:0x157b count, records at 3c04:0x157d, owner byte +0x15)
   whose status byte (ai +0x56 + city) is 5 or 8; plans are 0x5c-byte records from ai +0x24c (four checked for
   active, the count in word +0x24a). It needs a supplier, fewer active plans than the count, and 3 or more
   suppliers when a plan is already active. The first free plan slot (lowest number) is cleared, an opponent picked
   (5f19:0e04 with 0, an original callee), and a rally city chosen (5f19:01bb) with objectives at plan +0x25a and
   costs at +0x272; no opponent leaves the slot cleared, no rally clears it again. Otherwise the plan is made
   active, opponent (+0x24e) and rally (+0x250) written, the rally city's status byte becomes 7, policy flags are
   rolled (5f19:06a0), the side's attitude to the opponent in the relations block (3c04:0x153b, 8 bytes a side)
   is set to 8 in bits 2..3, donor slots naming the rally city are released (5f19:083e), the march plan is made
   (5f19:09ca, original callee) and the suppliers are reviewed (59bf:01b3). */
void w2c_createAssaultPlanBlock(W2cRandom *r, const uint8_t *side, const uint8_t *cityCount, const uint8_t *cities,
                                uint8_t *relations, const uint8_t *personality, const uint8_t *levels,
                                const uint8_t *sides, const uint8_t *traits, const uint8_t *links, uint8_t **handle,
                                uint8_t **table, uint8_t *ai)
{
    uint16_t current = word16(side, 0);
    int16_t suppliers = 0;
    int16_t active = 0;
    int16_t slot = -1;

    if (word16(ai, 0) == 0)
        return;
    for (uint16_t city = word16(cityCount, 0); city != 0;) {
        city--;
        if (cityByte(cities, city, 0x15) == (int16_t)current &&
            (ai[(uint16_t)(0x56 + city)] == 5 || ai[(uint16_t)(0x56 + city)] == 8))
            suppliers++;
    }
    for (uint16_t k = 4; k-- != 0;) {
        if (word16(ai, (uint16_t)(k * 0x5c + 0x24c)) != 0)
            active++;
    }
    if ((int16_t)word16(ai, 0x24a) <= active || suppliers == 0)
        return;
    if (active != 0 && suppliers < 3)
        return;
    for (uint16_t n = word16(ai, 0x24a); n != 0;) {
        n--;
        if (word16(ai, (uint16_t)(n * 0x5c + 0x24c)) == 0)
            slot = (int16_t)n;
    }
    if (slot == -1)
        return;
    w2c_clearAssaultPlanBlock(ai, slot);
    int16_t opponent = W2C_CALL(w2c_pickAssaultOpponentBlocks)(0);
    if (opponent == -1)
        return;
    uint16_t plan = (uint16_t)(slot * 0x5c);
    int16_t rally = w2c_chooseAssaultRallyBlock(r, slot, opponent, ai + (uint16_t)(plan + 0x25a),
                                                ai + (uint16_t)(plan + 0x272), handle, table, side, cityCount,
                                                cities, ai, links);
    if (rally == -1) {
        w2c_clearAssaultPlanBlock(ai, slot);
        return;
    }
    put16(ai, (uint16_t)(plan + 0x24c), 1);
    put16(ai, (uint16_t)(plan + 0x24e), (uint16_t)opponent);
    put16(ai, (uint16_t)(plan + 0x250), (uint16_t)rally);
    ai[(uint16_t)(0x56 + rally)] = 7;
    w2c_rollAssaultPolicyBlock(r, slot, side, personality, levels, sides, ai);
    uint16_t at = (uint16_t)(current * 8 + (uint16_t)opponent);
    relations[at] = (uint8_t)((relations[at] & 0xf3) | 8);
    w2c_releaseRallyDonorsBlock(ai, (uint8_t *)cities, rally);
    W2C_CALL(w2c_planAssaultMarchBlocks)(slot);
    w2c_reviewAssaultSuppliersBlock(side, cityCount, cities, traits, ai);
}
