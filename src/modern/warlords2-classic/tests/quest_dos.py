"""Replay Classic temple quest assignments using each original's code and random state."""

import argparse
import csv
import ctypes as ct
import hashlib
from pathlib import Path
import struct
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_SP

from army_movement_dos import Site
from combat_dos import Battle, Combat, HeroBattleRecords
from compare_dos import Point, STACK, VERSIONS, WORD
from computer_dos import Computer
from gameplay_dos import CELLS, U8
from new_world_dos import NewWorld
from overlay_dos import load_overlay
from production_dos import Round, army_bytes
from random_dos import Random, prepare
from turn_dos import Item, PT, TurnDOS


ENTRIES = {"1.02": (0x4976, 0x0D7A), "1.02a": (0x4934, 0x0D7A), "1.11": (0x4AD2, 0x0D97)}
REWARDS = {"1.02": (0x1909, 0x1C02), "1.02a": (0x190B, 0x1C04), "1.11": (0x1A53, 0x1E42)}
CHECKS = {"1.02": (0x1DED, 0x42C4), "1.02a": (0x1DF9, 0x42F6), "1.11": (0x2075, 0x47F4)}


def run_edition(lib, binary, edition, analysis, scenario):
    dos = TurnDOS(binary, edition, analysis)
    dos.frames, dos.reply = [], lambda _: 0
    dos.turn_events = []
    segment, entry = ENTRIES[edition]
    dos.entries["questAssign"] = segment - 0x1000, entry
    dos.entries["requestQuest"] = segment - 0x1000, 0x11B
    load_overlay(dos, binary, analysis, "questAssign", full_segment=True)
    rng_state = prepare(dos, binary, analysis)
    with (analysis / "calls.tsv").open() as f:
        edges = list(csv.DictReader(f, delimiter="\t"))

    assignment = [edge for edge in edges if edge["caller"] == f"{segment:04x}:{entry:04x}"]
    later = edition == "1.11"
    functions = (0, 5, 9, 11, 12, 15) if later else (0, 5, 7, 13, 14, 17)
    for name, index in zip(("questHistory", "itemPosition", "itemReserved", "reveal", "questSite", "magicalType"), functions):
        seg, ip = (int(part, 16) for part in assignment[index]["callee"].split(":"))
        dos.entries[name] = seg - 0x1000, ip
        load_overlay(dos, binary, analysis, name, full_segment=name == "itemPosition")
    # Map drawing and the report dialog run after the original gameplay changes.
    for index in ((13, 14) if later else (15, 16)):
        pc = (segment - 0x1000) * 16 + int(assignment[index]["call_site"][5:], 16)
        assert dos.cpu.mem_read(pc, 1) == b"\x9a"
        dos.cpu.mem_write(pc, b"\x90" * 5)
    callback = dos.location("requestQuest")
    assert dos.cpu.mem_read(callback + 0xB, 1) == b"\x9a"
    assert dos.cpu.mem_read(callback + 0x11, 2) == b"\x0e\xe8"
    dos.cpu.mem_write(callback + 0xB, b"\x90" * 5)
    dos.cpu.mem_write(callback + 0x11, b"\x90" * 4)

    original_hero = dos.location("questAssign")
    hero_pointer = dos.ds * 16 + dos.word(original_hero + 0x14)
    traits_address = dos.ds * 16 + dos.word(dos.location("magicalType") + 0x13)
    side = 2
    covered = set()
    checked = 0
    for mode in ("stock", "scarce", "last quest"):
        for seed in (*range(1, 19), *range(173, 173 * 19, 173)):
            r = Round(dos, scenario, "shipped")
            r.rules.edition = {"1.02": 0, "1.02a": 2, "1.11": 1}[edition]
            rng, heroes, combat, ai = Random(seed), HeroBattleRecords(), Combat(), Computer()
            ai.rng, combat.heroes = ct.pointer(rng), ct.pointer(heroes)
            combat.allow_raze = mode != "scarce"
            ai.combat, r.turn.computer = ct.addressof(combat), ct.addressof(ai)
            ai.quest_game_ended = mode == "last quest"
            r.turn.active[3] = 1
            r.turn.hide_sites = r.rules.hidden_map = 1
            ai.quest_goal[side], ai.quest_progress[side] = 37, 1
            heroes.name[0].value = b"Quest Hero"
            dos.cpu.mem_write(dos.map_data + 0x223, bytes(heroes.name[0]))
            dos.cpu.mem_write(dos.map_data + 0x13E3, bytes(heroes.history))
            for off, value in ((0x114, combat.allow_raze), (0x11C, 1), (0x11E, 1), (0x124, 1),
                               (0x137 + 2 * side, 1), (0x137 + 2 * 3, 1), (0x15B, ai.quest_game_ended)):
                r.write_word(off, value)
            relations = (U8 * 80)()
            relations[side * 8 + 3] = 2
            r.turn.diplomacy = relations
            dos.cpu.mem_write(dos.map_data + 0x153B, bytes(relations[:64]))
            quest_record = dos.map_data + 0x1103 + 12 * side
            dos.cpu.mem_write(quest_record, struct.pack("<6h", 0, 0, 0, 0, 37, 1))

            overlay = (U8 * CELLS)()
            wm = NewWorld()
            wm.overlay, wm.diplomacy = overlay, 1
            r.turn.world_map = ct.addressof(wm)
            r.rules.visibility = overlay
            dos.cpu.mem_write(dos.visible, bytes(overlay))
            dos.cpu.mem_write(dos.status, b"\x01\x00")
            sites = (Site * 2)(Site(Point(30, 30), 1, 0, 0), Site(Point(34, 30), 2, 1, 0))
            r.world.sites, r.world.site_count = sites, len(sites)
            dos.cpu.mem_write(dos.map_data + 0x80F, struct.pack("<h", len(sites)))
            for i, site in enumerate(sites):
                dos.cpu.mem_write(dos.map_data + 0x811 + 31 * i, struct.pack(
                    "<2h20xB2x2H", site.position.x, site.position.y, site.type, site.rich, site.revealed_to))
            items = (Item * 22)()
            for i, item in enumerate(items):
                if i == 9 and mode == "stock":
                    item.location, item.carrier = 2, 1
                dos.cpu.mem_write(dos.map_data + 0xCE9 + 29 * i, struct.pack(
                    "<20s3B3h", b"Lost Treasure", item.power, item.amount, item.location, item.carrier, item.x, item.y))
            r.turn.economy.items = items

            r.world.army_count = 24 if mode == "stock" else 3
            r.write_word(0x181, r.world.army_count)
            for i in range(r.world.army_count):
                army = r.armies[i]
                army.position, army.owner, army.points = Point(30 + i, 30), 2 if i == 0 else 3, 9
                army.type = 28 if i == 0 or (i == 1 and mode == "stock") else 18
            dos.cpu.mem_write(dos.pool_seg * 16 + dos.pool_off, b"".join(map(army_bytes, r.armies)))
            r.turn.selected_hero = ct.addressof(r.armies[0])
            dos.cpu.mem_write(hero_pointer, struct.pack("<HH", dos.pool_off, dos.pool_seg))
            r.traits[:] = bytes(len(r.traits))
            r.traits[18 * 6] = 1
            dos.cpu.mem_write(traits_address, bytes(r.traits))

            dos.run("srand", seed)
            urgent = int(mode == "last quest" or (mode == "scarce" and seed % 2 == 0))
            if urgent:
                dos.run("questAssign", 1)
            else:
                dos.run("requestQuest")
            assert lib.w2c_assignTempleQuest(ct.byref(r.turn), urgent)
            expected = struct.unpack("<6h", dos.cpu.mem_read(quest_record, 12))
            actual = (ai.quest_active[side], ai.quest_type[side], ai.quest_hero[side],
                      ai.quest_target[side], ai.quest_goal[side], ai.quest_progress[side])
            assert expected == actual, (edition, mode, seed, expected, actual)
            assert dos.cpu.mem_read(rng_state, 4) == bytes(rng), (edition, mode, seed, "random state")
            assert dos.cpu.mem_read(dos.map_data + 0x13E3, ct.sizeof(heroes.history)) == bytes(heroes.history)
            assert dos.cpu.mem_read(dos.visible, CELLS) == bytes(overlay)
            for i, site in enumerate(sites):
                assert dos.word(dos.map_data + 0x82E + 31 * i) == site.revealed_to
            assert lib.w2c_hasActiveQuest(ct.byref(r.turn))
            covered.add(actual[1])
            checked += 1
    assert covered == set(range(7)), (edition, covered)
    print(edition, checked, "original assignments matched across all seven quest types")

    dos.entries["templeDialog"] = segment - 0x1000, 0
    base = dos.location("templeDialog")
    gate = []

    def read_gate(cpu, *_):
        args = cpu.mem_read(16 * STACK + cpu.reg_read(UC_X86_REG_SP), 4)
        gate.append(struct.unpack("<2H", args))

    dos.cpu.hook_add(UC_HOOK_CODE, read_gate, begin=base + 0x10C, end=base + 0x10C)
    for edge in edges:
        if edge["caller"] == f"{segment:04x}:0000":
            offset = int(edge["call_site"][5:], 16)
            if offset != 0x19:  # Keep the actual site lookup.
                assert dos.cpu.mem_read(base + offset, 1) == b"\x9a"
                dos.cpu.mem_write(base + offset, b"\x90" * 5)
    r.s.leader = ct.pointer(r.armies[0])
    hero_far = struct.pack("<HH", dos.pool_off, dos.pool_seg)
    dos.cpu.mem_write(dos.leader, hero_far)
    square = 30 * 112 + 30
    r.tiles[square] = 9
    r.classes[9] = 11
    dos.cpu.mem_write(dos.tile_base + 2 * square, struct.pack("<H", 9))
    dos.cpu.mem_write(dos.class_base + 9, b"\x0b")
    for enabled, active, has_hero in ((1, 0, True), (0, 0, True), (1, 1, True), (1, 0, False)):
        r.turn.hide_sites, ai.quest_active[side] = enabled, active
        r.turn.selected_hero = ct.addressof(r.armies[0]) if has_hero else None
        r.write_word(0x11E, enabled)
        dos.cpu.mem_write(quest_record, struct.pack("<h", active))
        dos.cpu.mem_write(hero_pointer, hero_far if has_hero else bytes(4))
        dos.run("templeDialog")
        assert gate[-1] == (0x14C if later else 0x149, 1 if enabled and not active and has_hero else 2), (edition, gate[-1])
        assert bool(lib.w2c_canRequestTempleQuest(ct.byref(r.turn))) == (gate[-1][1] == 1)
    print(edition, len(gate), "original temple quest button states matched")

    choose, give = REWARDS[edition]
    dos.entries["chooseReward"] = segment - 0x1000, choose
    dos.entries["giveReward"] = segment - 0x1000, give
    reward_types = set()
    for gold, age, rich, spare_item in ((50, 10, 0, False), (600, 21, 0, False), (400, 10, 1, False),
                                        (400, 10, 1, True), (650, 10, 1, False)):
        r.turn.round = age
        r.write_word(0x135, age)
        r.turn.gold[side] = gold
        r.write_word(0x185 + 20 * side, gold)
        r.turn.cities_owned[side] = 4
        dos.cpu.mem_write(dos.owned, bytes(r.turn.cities_owned))
        sites[1].rich, sites[1].revealed_to = rich, 0
        dos.cpu.mem_write(dos.map_data + 0x82C + 31, struct.pack("<2H", rich, 0))
        items[8].location, items[8].power = (0 if spare_item else 1), 6
        dos.cpu.mem_write(dos.map_data + 0xCE9 + 29 * 8 + 20, bytes((6, 0, items[8].location)))
        for seed in range(317, 317 * 24, 317):
            rng.state = seed
            dos.run("srand", seed)
            want = dos.run("chooseReward", 0x100, STACK)
            amount = WORD()
            got = lib.w2c_chooseQuestReward(ct.byref(r.turn), ct.byref(amount))
            assert (want, dos.word(16 * STACK + 0x100)) == (got, amount.value), (edition, seed, gold, age, rich, spare_item)
            assert dos.cpu.mem_read(rng_state, 4) == bytes(rng)
            reward_types.add(got)
    assert reward_types == set(range(4)), (edition, reward_types)
    print(edition, "115 original reward choices matched across all four types")

    # Load the award's display-independent helpers, including the real unit lookup and allocator.
    def calls_from(owner, ip):
        return [edge for edge in edges if edge["caller"] == f"{owner:04x}:{ip:04x}"]

    def load_target(name, row):
        seg, ip = (int(part, 16) for part in row["callee"].split(":"))
        dos.entries[name] = seg - 0x1000, ip
        load_overlay(dos, binary, analysis, name)
        return seg, ip

    awards = calls_from(segment, give)
    ally_at = 4 if edition != "1.02" else 3
    ally_seg, ally_ip = load_target("questAlly", awards[ally_at])
    ally_calls = calls_from(ally_seg, ally_ip)
    load_target("rewardUnit", ally_calls[0])
    load_target("rewardExperience", awards[-1])
    if edition != "1.02":
        load_target("rewardAllyType", awards[ally_at - 1])
    lookup = dos.location("rewardUnit")
    for offset in (3, 0x42):
        assert dos.cpu.mem_read(lookup + offset, 2) == b"\x0e\xe8"
        dos.cpu.mem_write(lookup + offset, b"\x90" * 4)
    types = (U8 * (29 * 62)).from_buffer_copy((scenario.parents[1] / "TERRAIN0/ARMYTYPE.DAT").read_bytes())
    ai.records = types
    dos.cpu.mem_write(0xD4000, bytes(types))
    dos.cpu.mem_write(dos.ds * 16 + dos.word(lookup + 0x12), struct.pack("<HH", 0, 0xD400))
    # Keep actual site terrain updates and bypass only the two displays they can request.
    update_seg, update_ip = load_target("rewardSiteTiles", awards[2])
    update_calls = calls_from(update_seg, update_ip)
    for call in [awards[1], *update_calls]:
        seg, off = (int(part, 16) for part in call["call_site"].split(":"))
        pc = (seg - 0x1000) * 16 + off
        assert dos.cpu.mem_read(pc, 1) == b"\x9a"
        dos.cpu.mem_write(pc, b"\x90" * 5)

    r.turn.hide_sites = 1
    dos.site_positions = [(site.position.x, site.position.y) for site in sites]
    r.write_word(0x11E, 1)
    r.turn.gold[side] = 29000
    r.write_word(0x185 + 20 * side, 29000)
    ai.quest_hero[side] = 0
    dos.cpu.mem_write(quest_record + 4, b"\0\0")
    r.traits[18 * 6] = 2
    dos.cpu.mem_write(traits_address, bytes(r.traits))
    for reward, value in ((0, 8), (1, 1), (2, 3000), (3, 4)):
        dos.run("giveReward", reward, value)
        lib.w2c_giveQuestReward(ct.byref(r.turn), reward, value)
        assert dos.cpu.mem_read(dos.map_data + 0x13E3, ct.sizeof(heroes.history)) == bytes(heroes.history)
        assert bytes(heroes.advancement) == dos.cpu.mem_read(dos.map_data + 0x5E3, len(heroes.advancement))
        assert dos.cpu.mem_read(dos.visible, CELLS) == bytes(overlay)
        assert dos.word(dos.map_data + 0x82E + 31) == sites[1].revealed_to
        assert dos.cpu.mem_read(dos.map_data + 0xCE9 + 29 * 8 + 22, 3) == struct.pack("<Bh", items[8].location, items[8].carrier)
        r.check((edition, reward, value))
    print(edition, "all four original reward awards matched")

    check, roster = CHECKS[edition]
    dos.entries["questCheck"] = segment - 0x1000, check
    dos.computer_turn = 1  # Suppress native message boxes while retaining the same quest updates and awards.
    r.turn.round = 10
    r.write_word(0x135, 10)
    r.turn.gold[side] = 50
    r.write_word(0x185 + 20 * side, 50)
    r.traits[18 * 6] = 1
    dos.cpu.mem_write(traits_address, bytes(r.traits))
    r.armies[0].position = r.cities[0].position
    r.armies[1].type = 28
    r.armies[1].owner = 3
    army_pool = dos.pool_seg * 16 + dos.pool_off
    dos.cpu.mem_write(army_pool, army_bytes(r.armies[0]) + army_bytes(r.armies[1]))
    town = r.cities[0].position
    tile = town.y * 112 + town.x
    r.classes[10], r.classes[12] = 10, 7
    dos.cpu.mem_write(dos.class_base + 10, bytes(r.classes[10:13]))
    baseline_gold = r.turn.gold[side]
    baseline_armies = bytes(r.armies)
    baseline_count = r.world.army_count
    baseline_tiles = bytes(r.tiles)

    cases = (
        (-1, 0, 2, 0, 0, 0, True, 3, 10, -1),  # Target hero has already disappeared.
        (-1, 6, 0, 0, 50, 10, True, 3, 10, 0),  # Alive quest can continue next turn.
        (0, 0, 1, 0, 0, 0, True, 3, 10, 1),    # Named enemy hero was killed.
        (0, 2, 28, 0, 0, 0, True, 3, 10, 1),   # The requested unit type was slain.
        (0, 3, 3, 0, 2, 0, True, 3, 10, 0),    # Faction body count advances by one.
        (0, 3, 3, 0, 2, 1, True, 3, 10, 1),    # The final casualty completes the quest.
        (0, 0, 1, 0, 0, 0, False, 3, 10, 0),   # A battle without the quest hero earns nothing.
        (1, 6, 0, 50, 100, 0, True, 3, 10, 0), # Gold advances the total without completing it.
        (1, 6, 0, 50, 100, 50, True, 3, 10, 1),
        (1, 4, 0, 50, 0, 0, True, 2, 10, -1),  # Pillaging the city required for occupation fails.
        (2, 5, 0, 0, 0, 0, True, 15, 12, 1),   # Razing the target with the hero involved wins.
        (2, 5, 0, 0, 0, 0, False, 15, 12, 0),  # A hero elsewhere discovers the loss on the next turn.
        (2, 4, 0, 0, 0, 0, True, 15, 12, -1),  # Target required for occupation was destroyed.
        (3, 1, 9, 0, 0, 0, True, 3, 10, 1),    # Hero took the required item; it is consumed.
        (4, 4, 0, 0, 0, 0, True, 2, 10, 1),    # Hero's party occupies the required city.
        (4, 4, 0, 0, 0, 0, False, 2, 10, -1),  # Someone else occupies the city.
        (4, 5, 0, 0, 0, 0, True, 2, 10, -1),   # Occupation fails a raze quest.
    )
    for event, quest_type, target, value, goal, progress, joined, owner, terrain, result in cases:
        ct.memmove(ct.addressof(r.armies), baseline_armies, len(baseline_armies))
        if event == 2 and not joined:
            r.armies[0].position = Point(30, 30)
        r.world.army_count = baseline_count
        r.write_word(0x181, baseline_count)
        dos.cpu.mem_write(army_pool, b"".join(map(army_bytes, r.armies)))
        ct.memmove(ct.addressof(r.tiles), baseline_tiles, len(baseline_tiles))
        r.tiles[tile] = terrain
        dos.cpu.mem_write(dos.tile_base, bytes(r.tiles))
        r.cities[0].owner = owner
        r.source[0x157D + 21] = owner
        dos.cpu.mem_write(dos.map_data + 0x157D + 21, bytes((owner,)))
        r.turn.gold[side] = baseline_gold
        r.write_word(0x185 + 20 * side, baseline_gold)
        items[9].location, items[9].carrier = 3, 0
        dos.cpu.mem_write(dos.map_data + 0xCE9 + 29 * 9 + 22, struct.pack("<Bh", 3, 0))
        ai.quest_active[side], ai.quest_type[side], ai.quest_target[side] = 1, quest_type, target
        ai.quest_goal[side], ai.quest_progress[side], ai.quest_notice[side], ai.quest_battle_hero = goal, progress, 0, joined
        dos.cpu.mem_write(quest_record, struct.pack("<6h", 1, quest_type, 0, target, goal, progress))
        dos.cpu.mem_write(dos.ds * 16 + roster, struct.pack("<BB4H", 1, 1, dos.pool_off + (0 if joined else 44), dos.pool_seg, 0, 0))
        dos.cpu.mem_write(dos.ds * 16 + roster + 34, struct.pack("<HH", dos.pool_off + 22, dos.pool_seg))
        for offset, data in ((-0xC9, 3), (-0x98, 0), (-0x70, 28)):
            dos.cpu.mem_write(dos.ds * 16 + roster + offset, bytes((data,)))
        battle = Battle()
        battle.attacker_count = battle.defender_count = 1
        battle.attackers[0].index = 0 if joined else 2
        battle.defenders[0].index, battle.defenders[0].type, battle.defenders[0].alive = 1, 28, 0
        native = dos.run("questCheck", event, 0, value, 0, 0)
        if event == 0:
            lib.w2c_checkBattleQuest(ct.byref(r.turn), ct.byref(battle), 3)
        else:
            lib.w2c_checkQuest(ct.byref(r.turn), event, 0, 9 if event == 3 else value)
        actual = (ai.quest_active[side], ai.quest_type[side], ai.quest_hero[side], ai.quest_target[side],
                  ai.quest_goal[side], ai.quest_progress[side])
        assert tuple(struct.unpack("<6h", dos.cpu.mem_read(quest_record, 12))) == actual, (edition, event, quest_type, actual)
        assert (native, ai.quest_notice[side]) == (int(result == 1), result), (edition, event, quest_type, native, ai.quest_notice[side])
        assert dos.cpu.mem_read(rng_state, 4) == bytes(rng)
        assert dos.cpu.mem_read(dos.map_data + 0x13E3, ct.sizeof(heroes.history)) == bytes(heroes.history)
        assert bytes(heroes.advancement) == dos.cpu.mem_read(dos.map_data + 0x5E3, len(heroes.advancement))
        assert items[9].location == dos.cpu.mem_read(dos.map_data + 0xCE9 + 29 * 9 + 22, 1)[0]
        r.check((edition, event, quest_type))
    print(edition, len(cases), "original quest completion, progress and failure cases matched")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for argument in ("library", "research", "scenario"):
        parser.add_argument(argument, type=Path)
    args = parser.parse_args()
    lib = ct.CDLL(str(args.library.resolve()))
    lib.w2c_assignTempleQuest.argtypes = [PT, WORD]
    lib.w2c_hasActiveQuest.argtypes = [PT]
    lib.w2c_canRequestTempleQuest.argtypes = [PT]
    lib.w2c_chooseQuestReward.argtypes = [PT, ct.POINTER(WORD)]
    lib.w2c_giveQuestReward.argtypes = [PT, ct.c_int, WORD]
    lib.w2c_giveQuestReward.restype = None
    lib.w2c_checkBattleQuest.argtypes = [PT, ct.POINTER(Battle), ct.c_int]
    lib.w2c_checkQuest.argtypes = [PT, ct.c_int, ct.c_int, ct.c_int]
    for edition, (directory, digest) in VERSIONS.items():
        binary = (args.research / "references/local-builds" / directory / "WARLORD2.EXE").read_bytes()
        assert hashlib.sha256(binary).hexdigest() == digest
        run_edition(lib, binary, edition, args.research / "decompilation" / f"classic-{edition}", args.scenario)
