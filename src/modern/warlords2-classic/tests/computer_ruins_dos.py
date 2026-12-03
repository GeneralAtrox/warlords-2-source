"""Compare original Classic AI ruin goals, scouting targets and visibility updates."""

import argparse
import ctypes as ct
import hashlib
from pathlib import Path
import struct

from unicorn.x86_const import UC_X86_REG_AX, UC_X86_REG_SP
from army_movement_dos import Event, Site
from combat_dos import Combat, HeroBattleRecords
from compare_dos import Cache, Point, STACK, VERSIONS, WORD
from computer_dos import Computer, ComputerDOS
from gameplay_dos import CELLS, U8
from new_world_dos import NewWorld
from production_dos import Round, army_bytes
from random_dos import Random, prepare
from ruin_dos import RuinState
from turn_dos import Item, PT


ENTRIES = {
    "1.02": ("6087:0fda", "6087:0efc", "57ea:177f", "6087:07ea"),
    "1.02a": ("604a:0fda", "604a:0efc", "57aa:177f", "604a:07ea"),
    "1.11": ("628c:11fd", "628c:0f6c", "598c:1783", "628c:0858"),
}


class RuinTargets(ct.Structure):
    _fields_ = [(name, WORD) for name in ("temple", "temple_distance", "site", "site_distance")]


class HeroTargets(ct.Structure):
    _fields_ = [("ruins", RuinTargets)] + [(name, WORD) for name in ("city", "city_distance", "item", "item_distance")]


def pair(point):
    return point.x, point.y


def square(x, y):
    return y * 112 + x


def compare(lib, binary, edition, analysis, install):
    dos = ComputerDOS(binary, edition, analysis, install)
    dos.port_calls = 0
    later = edition == "1.11"
    for name, address in zip(("ruinScan", "goalChoice", "scoutScan", "ruinOrder"), ENTRIES[edition]):
        segment, ip = (int(part, 16) for part in address.split(":"))
        dos.entries[name] = segment - 0x1000, ip
        dos.load(name)
    dos.alias("siteEligible", "ruinScan", 2 if later else 0)
    dos.alias("templeFlag", "ruinScan", 4 if later else 2)
    dos.alias("templeNumber", "templeFlag", 0)
    dos.alias("scoutCity", "scoutScan", 2)
    dos.alias("scoutSite", "scoutScan", 3)
    dos.alias("revealStep", "placeStackAtStep", 8)
    dos.alias("collectParty", "ruinOrder", 1)
    dos.alias("setupParty", "ruinOrder", 10 if later else 11)
    dos.alias("populateParty", "collectParty", 0)
    for name in ("siteEligible", "templeFlag", "templeNumber", "scoutCity", "scoutSite", "revealStep",
                 "visibleNearArmy", "collectParty", "setupParty", "populateParty", "setArmyOrderTarget"):
        dos.load(name)
    for index in ((5, 6) if later else (3, 4)):
        dos.omit("ruinScan", index)
    if later:
        dos.omit("goalChoice", 4)
        dos.omit("goalChoice", 5)
    orders = []

    def record_march(cpu, _pc, _size, _context):
        sp = 16 * STACK + cpu.reg_read(UC_X86_REG_SP)
        orders.append(struct.unpack("<3h", cpu.mem_read(sp, 6)))
        cpu.reg_write(UC_X86_REG_AX, 4)

    # Movement is covered separately. Keep the original party collection and
    # order writer, and record the next ordinary march request.
    for index in ((5, 6, 7) if later else (5, 6, 7, 8)):
        dos.omit("ruinOrder", index)
    dos.omit("ruinOrder", 11 if later else 12, record_march)
    dos.omit("setupParty", 3)
    rng_state = prepare(dos, binary, analysis)
    scenario = install / "ERYTHEA/ERYTHEA.SCN"
    side = 2
    bank = 0xD500
    scratch = bank * 16
    player_pointer = struct.pack("<HH", 0, dos.AI_SEG)
    positions = ((26, 29), (31, 30), (33, 30), (35, 30), (39, 30), (24, 30), (47, 31), (34, 32))
    for case in range(12):
        r = Round(dos, scenario, "shipped")
        r.rules.edition = {"1.02": 0, "1.02a": 2, "1.11": 1}[edition]
        ai, rng = Computer(), Random(103 + case)
        ai.rng, r.turn.computer = ct.pointer(rng), ct.addressof(ai)
        ai.player[side].settings[0x48 // 2] = int(case in (5, 6))
        ai.player[side].garrison[1] = 2 if case % 2 else 6
        ai.quest_active[side] = int(case == 10)
        r.turn.hide_sites = int(case in (2, 3, 10))
        r.turn.round = (1, 2, 4, 9)[case % 4]
        visibility = (U8 * CELLS)()
        r.rules.visibility = visibility
        r.classes[9], r.classes[8] = 11, 7
        r.tiles[:] = (0x0F08,) * CELLS
        raw = bytearray()
        sites = (Site * len(positions))()
        for k, (x, y) in enumerate(positions):
            kind = 1 if k in (0, 1, 7) else 4
            rich = int(k in (4, 6))
            sites[k] = Site(Point(x, y), kind, rich, 0xFF)
            r.tiles[square(x, y)] = 0x0F09 | (0x4000 if k in (1, 2) and case % 3 == 1 else 0)
            if k != 2 or not case % 2:
                visibility[square(x, y + 1)] = 32
            raw.extend(struct.pack("<hh20x3B2H", x, y, kind, 0, 0, rich, 0xFF))
        r.world.sites, r.world.site_count = sites, len(sites)
        r.world.army_count = 2
        for i, army in enumerate(r.armies[:2]):
            army.position, army.owner, army.type, army.points = Point(30 - i, 30), side, 28, 10
            army.flags = 2 if case % 3 == 2 else 0
            army.orders = (1 if case % 4 == 3 else 2 if case % 4 == 2 else 0) if i == 0 else 3
            army.vector = (3 if case % 2 else 2) << 1
            dos.cpu.mem_write(dos.pool_seg * 16 + dos.pool_off + i * 22, army_bytes(army))
        dos.cpu.mem_write(dos.locked_ai, player_pointer)
        dos.cpu.mem_write(dos.AI_SEG * 16, bytes(ai.player[side]))
        dos.cpu.mem_write(dos.map_data + 0x80F, struct.pack("<h", len(sites)) + raw)
        dos.cpu.mem_write(dos.class_base, bytes(r.classes))
        dos.cpu.mem_write(dos.tile_base, bytes(r.tiles))
        dos.cpu.mem_write(dos.visible, bytes(visibility))
        r.write_word(0x135, r.turn.round)
        r.write_word(0x11E, r.turn.hide_sites)
        r.write_word(0x1103 + side * 12, ai.quest_active[side])
        for index in range(len(sites)):
            assert dos.run("siteEligible", index, 0) == lib.w2c_computerCanSearchSite(ct.byref(r.turn), index, 0)
        heroes = (WORD * 6)(0, 1, -1, -1, -1, -1)
        dos.cpu.mem_write(scratch, bytes(heroes) + bytes(52))
        dos.run("ruinScan", 0, 0, bank)
        targets = HeroTargets()
        lib.w2c_findComputerRuin(ct.byref(r.turn), 0, heroes, ct.byref(targets.ruins))
        assert dos.cpu.mem_read(scratch + 0x30, 8) == bytes(targets.ruins), (edition, case,
            struct.unpack("<4h", dos.cpu.mem_read(scratch + 0x30, 8)), struct.unpack("<4h", bytes(targets.ruins)))
        for city, item in ((-1, -1), (2, -1), (-1, 9), (3, 9)):
            targets.city, targets.city_distance, targets.item, targets.item_distance = city, 6, item, 5
            current_city = 1 if case % 3 == 0 else -1
            dos.cpu.mem_write(scratch + 0xC, struct.pack("<h", current_city))
            dos.cpu.mem_write(scratch + 0x30, bytes(targets))
            dos.cpu.mem_write(rng_state, bytes(rng))
            original = dos.run("goalChoice", 0, 0, bank) & 0xFF
            assert original == lib.w2c_chooseComputerHeroGoal(ct.byref(r.turn), ct.byref(targets), current_city)
            assert dos.cpu.mem_read(rng_state, 4) == bytes(rng)

    for case in range(12):
        r = Round(dos, scenario, "shipped")
        ai, rng = Computer(), Random(50 + case)
        ai.rng, r.turn.computer = ct.pointer(rng), ct.addressof(ai)
        world_map = NewWorld()
        overlay = (U8 * CELLS)()
        world_map.overlay, r.turn.world_map = overlay, ct.addressof(world_map)
        r.rules.visibility, r.rules.hidden_map = overlay, 1
        costs = (WORD * 12)(1, 1, 0, 0, 4, 0, 1, 1, 1, 1, 1, 1)
        r.sys.map.cost = costs
        r.s.status = 2 if case % 3 == 0 else 1
        r.s.bonus = case % 2
        army = r.armies[0]
        army.position = Point(1, 1) if case >= 8 else Point(30, 30)
        army.type, army.owner, army.flags, army.home_city = 19, side, (0x1000 if case % 4 == 0 else 0), 0
        x, y = pair(army.position)
        for terrain in range(12):
            r.classes[terrain] = terrain
        r.tiles[:] = (0x0F07,) * CELLS
        for dx in range(-5, 5):
            for dy in range(-5, 5):
                if x+dx < 0 or y+dy < 0:
                    continue
                at = square(x + dx, y + dy)
                r.tiles[at] = 0x0F00 | (2, 5, 7, 4, 7)[(abs(dx) + 3 * abs(dy)) % 5]
                overlay[at] = (32 if case == 7 or abs(dx) + abs(dy) < 3 else 0) | int(dx == dy)
        r.tiles[square(x + 1, y + 1)] = 0x0F0B
        if case % 3 == 1:
            r.tiles[square(x + 2, y + 1)] = 0x030A
        dos.cpu.mem_write(dos.pool_seg * 16 + dos.pool_off, army_bytes(army))
        dos.cpu.mem_write(dos.class_base, bytes(r.classes))
        dos.cpu.mem_write(dos.tile_base, bytes(r.tiles))
        dos.cpu.mem_write(dos.visible, bytes(overlay))
        dos.cpu.mem_write(dos.cost_base, bytes(costs))
        dos.cpu.mem_write(dos.bonus, struct.pack("<h", r.s.bonus))
        dos.cpu.mem_write(dos.status, struct.pack("<h", r.s.status))
        dos.cpu.mem_write(rng_state, bytes(rng))
        r.write_word(0x124, 1)
        original_output = (-1, -1, 0, -1, -1)
        dos.cpu.mem_write(scratch, struct.pack("<5h", *original_output))
        original = dos.run("scoutScan", 0, 0, bank, 2, bank, 4, bank, 6, bank, 8, bank)
        frontier, priority, target = Point(-1, -1), WORD(), Point(-1, -1)
        native = lib.w2c_findRuinAllySearch(ct.byref(r.turn), 0, ct.byref(frontier), ct.byref(priority), ct.byref(target))
        assert original == native, (edition, case, "scout result", original, native)
        actual = (*pair(frontier), priority.value, *pair(target))
        assert dos.cpu.mem_read(scratch, 10) == struct.pack("<5h", *actual), (edition, case,
            struct.unpack("<5h", dos.cpu.mem_read(scratch, 10)), actual)
        assert dos.cpu.mem_read(rng_state, 4) == bytes(rng)
        step = Point(x + 2, y + 1)
        original = dos.run("revealStep", side, step.x, step.y)
        assert original == lib.w2c_revealComputerSearchStep(ct.byref(r.turn), step)
        assert dos.cpu.mem_read(dos.visible, CELLS) == bytes(overlay)

    for case in range(4):
        r = Round(dos, scenario, "shipped")
        r.turn.levels[side] = r.rules.computer_turn = 1
        ai, rng = Computer(), Random(1)
        ai.rng, r.turn.computer = ct.pointer(rng), ct.addressof(ai)
        p = Point(30 + case, 24)
        sites = (Site * 1)(Site(p, 4, 0, 255))
        r.world.sites, r.world.site_count = sites, 1
        dos.cpu.mem_write(dos.map_data + 0x80F, struct.pack("<3h20x3B2H", 1, p.x, p.y, 4, 0, 0, 0, 255))
        r.world.army_count = 3
        r.write_word(0x181, 3)
        r.strength[29 * side + 28], r.strength[29 * side + 19] = 9, 4
        dos.cpu.mem_write(dos.map_data + 0x60B, bytes(r.strength))
        all_armies = 16 * dos.pool_seg + dos.pool_off
        for index, army in enumerate(r.armies[:3]):
            army.type, army.owner, army.points = 28 if index == 0 else 19, side, 8
            army.base_movement = 10 if index == 1 and case == 2 else 14
            army.position = Point(30 + (index == 2), 30)
            army.flags, army.orders, army.vector, army.reserved = 0xA1, 0x30, 1, 0
            if index == 1 and case % 2:
                army.orders = 0x40
            if index == 2:
                army.reserved = 1
            dos.cpu.mem_write(all_armies + index * 22, army_bytes(army))
        field = [-1] * 32
        field[0], field[0x34 // 2] = 0, 0
        dos.cpu.mem_write(scratch, struct.pack("<32h", *field))
        orders.clear()
        result = dos.run("ruinOrder", 0, 3, 0, bank, 0)
        assert result & 255 == 1, (edition, case, result, orders)
        assert orders == [(p.x, p.y, 0)], (edition, case, orders)
        assert lib.w2c_issueComputerRuinOrder(ct.byref(r.turn), 0, 0, -1)
        updated = b"".join(map(army_bytes, r.armies[:3]))
        assert dos.cpu.mem_read(all_armies, 66) == updated, (edition, case, [
            (i, old, new) for i, (old, new) in enumerate(zip(dos.cpu.mem_read(all_armies, 66), updated)) if old != new
        ])
    check_native_phase(lib, dos, scenario, install, edition)
    print(edition, "96 legal sites, 12 scans, 48 goals, 4 issued orders, 12 scout destinations and reveal steps matched",
          flush=True)


def check_native_phase(lib, dos, scenario, install, edition):
    r = Round(dos, scenario, "shipped")
    side = r.rules.current_side
    r.rules.edition = {"1.02": 0, "1.02a": 2, "1.11": 1}[edition]
    r.rules.hidden_map = r.rules.computer_turn = r.world.player_level = r.turn.levels[side] = 1
    r.rules.city_count = 1
    r.turn.round = 4
    r.cities[0].position, r.cities[0].owner = Point(24, 30), side
    overlay, landscape, distances = (U8 * CELLS)(), (U8 * CELLS)(), (WORD * CELLS)()
    costs, cache = (WORD * 12)(*([1] * 12)), Cache()
    traits, flight, diplomacy = (U8 * (29 * 6))(), (U8 * 29)(), (U8 * 80)()
    units = (U8 * (29 * 62)).from_buffer_copy((install / "TERRAIN0/ARMYTYPE.DAT").read_bytes())
    lib.w2c_buildArmyMoveFlags(units, traits)
    for typ in range(29):
        flight[typ] = traits[6 * typ]
    assert flight[19] and traits[6 * 19 + 4]
    r.rules.visibility = overlay
    r.sys.cache, r.sys.terrain, r.sys.weights, r.sys.map.cost = ct.pointer(cache), landscape, distances, costs
    r.world.flight, r.world.relations, r.turn.unit_traits, r.turn.diplomacy = flight, diplomacy, traits, diplomacy
    world_map = NewWorld()
    world_map.overlay, r.turn.world_map = overlay, ct.addressof(world_map)
    ai, rng, combat, heroes = Computer(), Random(11), Combat(), HeroBattleRecords()
    ai.rng, ai.records, combat.heroes, combat.cities = ct.pointer(rng), units, ct.pointer(heroes), r.cities
    ai.combat, r.turn.computer = ct.addressof(combat), ct.addressof(ai)
    r.turn.economy.items = (Item * 22)()
    r.classes[7], r.classes[9] = 7, 11
    r.tiles[:] = (0x0F07,) * CELLS
    p = Point(31, 30)
    r.tiles[square(p.x, p.y)] = 0x0F09
    r.tiles[square(30, 30)] = 0x1207
    overlay[square(30, 30)] = 32
    sites = (Site * 1)(Site(p, 5, 1, 255))
    r.world.sites, r.world.site_count = sites, 1
    contents, guards = (U8 * 1)(0), (U8 * 1)(19)
    ruins = RuinState(contents, guards)
    r.turn.ruins = ct.addressof(ruins)
    r.world.army_count = 1
    hero = r.armies[0]
    hero.position, hero.owner, hero.type, hero.experience = Point(30, 30), side, 28, 0
    hero.points, hero.base_movement, hero.flags, hero.strength = 8, 14, 1, 5
    hero.orders, hero.vector, hero.reserved = 0, 0, 0
    r.strength[side * 29 + 28] = 9
    r.strength[side * 29 + 19] = 5
    heroes.name[0].value, heroes.active[0] = b"Scouting Hero", 1

    def reveal(_, event, position):
        if event == 5:
            return lib.w2c_revealComputerSearchStep(ct.byref(r.turn), position)
        return 0xFFFFFFFF if event == 8 else 0

    r.world.event = Event(reveal)
    lib.w2c_setTerrain(ct.byref(r.sys), side, 1)
    lib.w2c_prepareComputerHeroes(ct.byref(r.turn))
    assert pair(hero.position) == pair(p) and r.tiles[square(p.x, p.y)] & 0x4000
    allies = r.armies[1:r.world.army_count]
    assert 3 <= len(allies) <= 4
    assert all(ally.type == 19 and ally.owner == side for ally in allies)
    assert any(pair(ally.position) != pair(p) for ally in allies)
    assert sum(bool(tile & 32) for tile in overlay) > 25


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("library", "research", "install"):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    lib = ct.CDLL(str(args.library.resolve()))
    lib.w2c_computerCanSearchSite.argtypes = [PT, ct.c_int, ct.c_int]
    lib.w2c_findComputerRuin.argtypes = [PT, ct.c_int, ct.POINTER(WORD), ct.POINTER(RuinTargets)]
    lib.w2c_findComputerRuin.restype = None
    lib.w2c_chooseComputerHeroGoal.argtypes = [PT, ct.POINTER(HeroTargets), ct.c_int]
    lib.w2c_issueComputerRuinOrder.argtypes = [PT, ct.c_int, ct.c_int, ct.c_int]
    lib.w2c_findRuinAllySearch.argtypes = [PT, ct.c_int, ct.POINTER(Point), ct.POINTER(WORD), ct.POINTER(Point)]
    lib.w2c_revealComputerSearchStep.argtypes, lib.w2c_revealComputerSearchStep.restype = [PT, Point], WORD
    lib.w2c_buildArmyMoveFlags.argtypes = [ct.POINTER(U8), ct.POINTER(U8)]
    lib.w2c_prepareComputerHeroes.argtypes = [PT]
    for edition, (directory, digest) in VERSIONS.items():
        binary = (args.research / "references/local-builds" / directory / "WARLORD2.EXE").read_bytes()
        assert hashlib.sha256(binary).hexdigest() == digest
        compare(lib, binary, edition, args.research / "decompilation" / f"classic-{edition}", args.install)
